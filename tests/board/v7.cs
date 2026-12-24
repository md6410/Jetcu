/*
 * Board V7 for the simulator Renode: the units of the RT1064 that Renode does not have, the
 * chips around it, power supply and motors. Written from the reference manual and the data
 * sheets, not from the firmware. Everything goes through one class, so that the units know
 * each other. Timing on the buses is not simulated: a transfer takes no time.
 */
using System;
using System.Collections.Generic;
using System.Globalization;
using System.Linq;
using System.Text;
using Antmicro.Renode.Core;
using Antmicro.Renode.Logging;
using Antmicro.Renode.Peripherals;
using Antmicro.Renode.Peripherals.Bus;
using Antmicro.Renode.Peripherals.Timers;
using Antmicro.Renode.Time;

namespace Antmicro.Renode.Peripherals.Jetcu
{
    public static class World
    {
        public static IMachine Machine;
        public static double Now { get { return Machine.ElapsedVirtualTime.TimeElapsed.TotalSeconds; } }
        public static uint[] Out = new uint[6], Dir = new uint[6];
        public static Dictionary<string, int[]> Pin = new Dictionary<string, int[]>();   // name: port, bit
        public static Dictionary<string, string> Adc = new Dictionary<string, string>(); // "1.13": name
        public static HashSet<string> Low = new HashSet<string>();                       // inputs held low by the test
        public static List<string> Errors = new List<string>();
        public static uint Reset = 1;

        public static void Error(string s) { if (Errors.Count < 20 && !Errors.Contains(s)) Errors.Add(s); }
        public static bool Driven(string name)
        {
            int[] p = Pin[name];
            return (Dir[p[0]] >> p[1] & 1) != 0 && (Out[p[0]] >> p[1] & 1) != 0;
        }
        public static bool IsOutput(string name) { int[] p = Pin[name]; return (Dir[p[0]] >> p[1] & 1) != 0; }

        // ---- supply: battery, precharge through resistors, main switch
        public static double Battery = 25.0, V28, GateSince = -1, last;
        public static bool Short;
        public static void Supply()
        {
            double dt = Now - last;
            last = Now;
            if (Short) V28 = 0.5;
            else if (Driven("MAIN_SW_EN")) {
                if (V28 < Battery - 2.5) Error("main switch closed onto " + V28.ToString("F1") + " V");
                V28 = Battery;
            }
            else if (Driven("PRECHARGE")) V28 += (Battery - 0.2 - V28) * (1 - Math.Exp(-dt / 0.15));
            else V28 *= Math.Exp(-dt / 2.0);
            if (!Driven("GATE_12V_EN")) GateSince = -1;
            else if (GateSince < 0) GateSince = Now;
        }
        public static double Gate { get { return GateSince >= 0 && Now - GateSince > 0.01 && V28 > 14 ? 12.0 : 0.0; } }

        public static bool Input(string name)
        {
            if (Low.Contains(name)) return false;
            if (name == "PG_12V") return Gate > 11;
            if (name.StartsWith("FUSE_")) return V28 > 5;
            return true;
        }

        // ---- engine and motors
        public static double EngineRpm, Egt = 21.0, Ohm = 107.79, Pascal, Throttle = 3.0;
        public static Motor[] Motors = { new Motor(2, "SP", 0.05, 30e-6, 0.001, 2e-6, 4), new Motor(1, "FP", 0.05, 30e-6, 0.001, 1e-6, 4),
            new Motor(0, "ST", 0.05, 30e-6, 0.002, 2e-5, 1) };

        public static double Voltage(string signal)
        {
            foreach (var m in Motors)
                if (signal.StartsWith(m.Name + "_"))
                    return m.Voltage(signal.Substring(3));
            Supply();
            switch (signal) {
            case "V_BUS": return Math.Max(V28 - 0.8, 0) * 2.2 / 102;
            case "V_28": return V28 * 7.68 / 107.68;
            default: return 1.65;
            }
        }
        // slow signals at the ADC128S102
        public static double[] Slow()
        {
            Supply();
            return new[] { 1.65, 1.65, 1.65, Throttle * 2.2 / 12.2, 0.5 * 0.6, 0, Gate / 4.9, 2.5 };
        }
    }

    // A three-phase motor with sine-shaped voltages at its bridge, edge by edge: the same
    // equations as in tests/host/motor_sim.h
    public class Motor
    {
        public Motor(int index, string name, double r, double l, double flux, double j, double pp)
        { Index = index; Name = name; this.r = r; this.l = l; this.flux = flux; this.j = j; this.pp = pp; }
        public readonly int Index;
        public readonly string Name;
        readonly double r, l, flux, j, pp;
        public double W, Theta;
        readonly double[] i = new double[3], v = new double[3], e = new double[3];
        double[] shunt = new double[3], volt = new double[3];                          // as sampled
        public bool Esc;                                     // fitted with the resistors for ESC
        public double Rpm { get { return W * 60 / (2 * Math.PI); } }

        // One step in which a leg is high for the part high[k]; off: both MOSFETs are off
        void Tick(double dt, double vb, double[] high, bool[] off)
        {
            double we = W * pp, torque = 0;
            int floating = 0, f = 0;
            for (int k = 0; k < 3; k++) {
                e[k] = -we * flux * Math.Sin(Theta - k * 2.0943951);
                if (!off[k]) v[k] = vb * high[k];
                else if (i[k] > 1e-3) v[k] = -0.7;
                else if (i[k] < -1e-3) v[k] = vb + 0.7;
                else { i[k] = 0; floating++; f = k; }
            }
            if (floating == 0) {
                double n = (v[0] + v[1] + v[2]) / 3;
                for (int k = 0; k < 3; k++) {
                    double was = i[k];
                    i[k] += (v[k] - n - e[k] - r * i[k]) / l * dt;
                    if (off[k] && was * i[k] <= 0) i[k] = 0;                       // a diode does not conduct backward
                }
                double rest = i[0] + i[1] + i[2];
                for (int k = 0, on = off.Count(x => !x); k < 3; k++) if (!off[k]) i[k] -= rest / on;
            } else if (floating == 1) {
                int a = (f + 1) % 3, b = (f + 2) % 3;
                v[f] = e[f] + 0.5 * (v[a] + v[b] - e[a] - e[b]);
                if (v[f] > vb + 0.7) i[f] = -2e-3; else if (v[f] < -0.7) i[f] = 2e-3;
                i[a] += (v[a] - v[b] - e[a] + e[b] - 2 * r * i[a]) / (2 * l) * dt;
                i[b] = -i[a] - i[f];
            } else {
                // The dividers pull the motor to ground, the lowest phase hangs at a diode
                double low = Math.Min(e[0], Math.Min(e[1], e[2]));
                for (int k = 0; k < 3; k++) { i[k] = 0; v[k] = e[k] + Math.Max(-low - 0.7, 0); }
            }
            for (int k = 0; k < 3; k++) torque -= flux * pp * Math.Sin(Theta - k * 2.0943951) * i[k];
            W += (torque - 0.004 * Math.Tanh(W) - 2e-9 * W * Math.Abs(W)) / j * dt;
            Theta = Math.IEEERemainder(Theta + W * pp * dt, 2 * Math.PI);
        }

        // One PWM period, which starts and ends in the middle of the low sides' time. mask(t): the legs that are off
        public void Period(double period, double vb, double[] up, double[] down, Func<double, int> mask, double sample)
        {
            if (Name == "ST" && World.EngineRpm > 0) W = World.EngineRpm * 2 * Math.PI / 60;
            const int n = 60;
            var high = new double[3];
            var off = new bool[3];
            int at = Math.Min((int)(sample * n), n - 1);
            for (int t = 0; t < n; t++) {
                double p0 = (double)t / n, p1 = (t + 1.0) / n;
                int m = mask(p1 * period);
                for (int k = 0; k < 3; k++) {
                    off[k] = (m >> k & 1) != 0;
                    high[k] = Math.Max(Math.Min(p1, down[k]) - Math.Max(p0, up[k]), 0) * n;
                }
                Tick(period / n, vb, high, off);
                if (t != at) continue;
                for (int k = 0; k < 3; k++) { volt[k] = v[k]; shunt[k] = v[k] < 0.5 * vb ? i[k] : 0; }
            }
        }
        public double Voltage(string s)
        {
            double ohm = Name == "ST" ? 0.001 : 0.002;
            int k = "UVW".IndexOf(s[s.Length - 1]);
            // + of the amplifier at the bridge: current into the motor lowers the output
            if (s == "ISUM") return 1.65 - 20 * ohm * (shunt[0] + shunt[1] + shunt[2]) / 3;
            if (s.StartsWith("I") || (s.StartsWith("ADC_") && !Esc)) return 1.65 - 20 * ohm * shunt[k];
            return Math.Max(volt[k], 0) * (Name == "ST" ? 2.2 / 102 : 2.2 / 35.2);
        }
    }

    // ------------------------------------------------------------------------------- chips
    public abstract class Chip { public string Name; public int Modes; public double MaxHz; public abstract byte Exchange(byte b, int n); }

    public class Icm : Chip
    {
        public Icm() { Name = "ICM_CS"; Modes = 9; MaxHz = 24e6; reg[0x75] = 0x47; }
        byte[] reg = new byte[128];
        int address;
        double next = -1;
        public static long Lost;
        long phase;
        Queue<byte> fifo = new Queue<byte>();
        void Fill()
        {
            if (reg[0x4E] != 3 || reg[0x16] != 0x40) return;
            if (next < 0) next = World.Now;
            while (next < World.Now) {
                double t = phase++ / 8000.0, a = Math.Sin(2 * Math.PI * World.EngineRpm / 60 * t) * (World.EngineRpm > 0 ? 1 : 0);
                next += 1 / 8000.0;
                if (fifo.Count > 2048 - 8) { Lost++; continue; }
                fifo.Enqueue(0x40);
                foreach (double g in new[] { a, 0.5, -1.0 }) {
                    int v = (int)(g * 2048);
                    fifo.Enqueue((byte)(v >> 8)); fifo.Enqueue((byte)v);
                }
                fifo.Enqueue(10);
            }
        }
        public override byte Exchange(byte b, int n)
        {
            if (n == 0) { address = b; Fill(); return 0; }
            int r = address & 127;
            if ((address & 128) == 0) {
                if (r == 0x11 && (b & 1) != 0) { reg = new byte[128]; reg[0x75] = 0x47; fifo.Clear(); next = -1; }
                else reg[r] = b;
                address++;
                return 0;
            }
            if (r == 0x30) return fifo.Count > 0 ? fifo.Dequeue() : (byte)0xFF;
            address++;
            if (r == 0x2E) return (byte)(fifo.Count >> 8);
            if (r == 0x2F) return (byte)fifo.Count;
            return reg[r];
        }
    }

    public class Max31856 : Chip
    {
        public Max31856() { Name = "TC_CS"; Modes = 0xA; MaxHz = 5e6; }
        byte[] reg = new byte[16];
        int address;
        public static bool Open;
        public override byte Exchange(byte b, int n)
        {
            if (n == 0) {
                address = b;
                int t = (int)Math.Round(World.Egt * 128) << 5;
                reg[0xC] = (byte)(t >> 16); reg[0xD] = (byte)(t >> 8); reg[0xE] = (byte)t; reg[0xF] = (byte)(Open ? 1 : 0); reg[0xA] = 25;
                if ((reg[0] & 0x80) == 0) reg[0xC] = reg[0xD] = reg[0xE] = 0;
                return 0;
            }
            int r = address++ & 15;
            if ((address - 1 & 128) != 0) { reg[r] = b; return 0; }
            return reg[r];
        }
    }

    public class Max31865 : Chip
    {
        public Max31865() { Name = "RTD_CS"; Modes = 0xA; MaxHz = 5e6; }
        byte config;
        int address;
        double bias = -1, done = -1;
        int value;
        public override byte Exchange(byte b, int n)
        {
            if (n == 0) { address = b; return 0; }
            int r = address & 15;
            bool write = (address & 128) != 0;
            address++;
            if (done >= 0 && World.Now >= done) { value = (int)(World.Ohm / 1000 * 32768) << 1; config &= 0xDF; done = -1; }
            if (write) {
                if (r != 0) return 0;
                if ((b & 0x80) != 0 && (config & 0x80) == 0) bias = World.Now;
                if ((b & 0x20) != 0) {
                    if ((config & 0x80) == 0 || World.Now - bias < 0.0099) World.Error("MAX31865: measured before the current was steady");
                    done = World.Now + 0.0625;
                }
                config = (byte)(b & 0xFD);
                return 0;
            }
            return r == 0 ? config : (r == 1 ? (byte)(value >> 8) : (r == 2 ? (byte)value : (byte)0));
        }
    }

    public class Adc128 : Chip
    {
        public Adc128() { Name = "ADC_CS"; Modes = 8; MaxHz = 16e6; }
        int channel, word;
        public override byte Exchange(byte b, int n)
        {
            if (n == 0) channel = 0;                         // the first conversion is always input 0
            if (n % 2 == 0) {
                word = (int)Math.Min(4095, World.Slow()[channel] / 3.3 * 4096);
                channel = b >> 3 & 7;
                return (byte)(word >> 8);
            }
            return (byte)word;
        }
    }

    // -------------------------------------------------------------------------- the units
    public class Unit : IDoubleWordPeripheral, IWordPeripheral, IBytePeripheral, IKnownSize
    {
        public Unit(IMachine machine, string kind, int number = 1)
        {
            World.Machine = machine;
            this.machine = machine;
            this.kind = kind;
            this.number = number;
            IRQ = new GPIO();
            if (kind == "wdog") {
                dog = new LimitTimer(machine.ClockSource, 1000, this, "dog", 1000, workMode: WorkMode.OneShot, eventEnabled: true);
                dog.LimitReached += delegate { World.Error("watchdog"); World.Reset = 0x10; machine.RequestReset(); };
            }
            if (kind == "pit") {
                pit = new LimitTimer(machine.ClockSource, 24000000, this, "pit", 1000, eventEnabled: true);
                pit.LimitReached += delegate { mem[0x10C / 4] = 1; Edges++; Pit(); };
            }
            if (kind == "pwm") {
                pwm = new LimitTimer(machine.ClockSource, 132000000, this, "pwm", 1000, eventEnabled: true);
                pwm.LimitReached += Period;
                Pwm[number - 1] = this;
            }
            if (kind == "etc") Etc = this;
            if (kind == "xbar") Xbar = this;
            if (kind == "spi") chips = number == 1 ? new Chip[] { new Icm() } : new Chip[] { new Max31856(), new Max31865(), new Adc128() };
            if (kind == "can") Can = this;
            Reset();
        }

        public long Size { get { return kind == "analog" ? 0x1000 : 0x4000; } }
        public GPIO IRQ { get; private set; }
        public void Reset()
        {
            Array.Clear(mem, 0, mem.Length);
            IRQ.Unset();
            if (dog != null) dog.Enabled = false;
            if (pit != null) pit.Enabled = false;
            if (pwm != null) pwm.Enabled = false;
            legs = 7; forceAt = -1; tripped = loaded = false;
            rx.Clear();
            switch (kind) {
            case "analog":                                   // as the boot program leaves it
                mem[0] = 0x80002042; mem[0x10 / 4] = 0x80003040; mem[0x30 / 4] = 0x80002001; break;
            case "ccm": mem[0x14 / 4] = 0x000A8200; mem[0x18 / 4] = 0x2DAE8324; for (int i = 0x68 / 4; i < 0x84 / 4; i++) mem[i] = 0xFFFFFFFF; break;
            case "dcdc": mem[0] = 0x80000000; mem[3] = 0x0E; break;
            case "src": mem[2] = World.Reset; World.Reset = 2; break;
            case "gpio": World.Out[number] = World.Dir[number] = 0; break;
            case "can": mem[0] = 0xD890000F; Boxes(); break;
            case "wdog": W16(0, 0x30); W16(8, 1); break;
            }
        }

        // ---- access
        ushort R16(long a) { return (ushort)(mem[a / 4] >> (a % 4 == 2 ? 16 : 0)); }
        void W16(long a, uint v) { int s = a % 4 == 2 ? 16 : 0; mem[a / 4] = mem[a / 4] & ~(0xFFFFu << s) | (v & 0xFFFF) << s; }
        public ushort ReadWord(long a) { return kind == "pwm" || kind == "wdog" || kind == "xbar" || kind == "timer" ? Read16(a) : (ushort)(ReadDoubleWord(a & ~3) >> (int)(a % 4 * 8)); }
        public void WriteWord(long a, ushort v)
        {
            if (kind == "wdog" && a == 2) {
                if (v == 0xAAAA && R16(2) == 0x5555 && dog.Enabled) dog.Value = dog.Limit;
                W16(2, v);
                return;
            }
            if (kind == "pwm" && a == 0x18E) v = (ushort)(R16(a) & ~v & 0xFF);        // flags: 1 clears
            W16(a, v);
            if (kind == "wdog" && a == 0 && (v & 4) != 0) { dog.Limit = ((ulong)(v >> 8) + 1) * 500; dog.Value = dog.Limit; dog.Enabled = true; }
            if (kind == "pwm" && a == 0x188) RunPwm(v);
            if (kind == "pwm" && (a == 0x182 || a == 0x180)) WriteMask(a == 0x182 ? v : 0xF000u);
            if (kind == "timer") WriteTimer(a, v);
        }
        ushort Read16(long a) { return kind == "pwm" && a == 0x18E ? (ushort)(R16(a) & 0xFF) : R16(a); }
        public byte ReadByte(long a) { return (byte)(ReadDoubleWord(a & ~3) >> (int)(a % 4 * 8)); }
        public void WriteByte(long a, byte v) { World.Error("byte written to " + kind); }

        public uint ReadDoubleWord(long a)
        {
            switch (kind) {
            case "gpio": return a == 0 ? World.Out[number] : (a == 4 ? World.Dir[number] : (a == 8 ? Port() : 0));
            case "analog": return a == 0 || a == 0x10 || a == 0x30 ? (mem[a / 4] & 0x7FFFFFFF) | ((mem[a / 4] & 0x2000) != 0 ? 0x80000000 : 0) : mem[a / 4];
            case "ccm": if (a == 0x48) return 0; break;
            case "spi": return ReadSpi(a);
            case "i2c": return ReadI2c(a);
            case "can": if (a == 0x20) return 0; break;
            }
            return mem[a / 4];
        }

        public void WriteDoubleWord(long a, uint v)
        {
            switch (kind) {
            case "gpio": WriteGpio(a, v); return;
            case "src": if (a == 8) { mem[2] &= ~v; return; } break;
            case "pit": WritePit(a, v); return;
            case "spi": WriteSpi(a, v); return;
            case "i2c": WriteI2c(a, v); return;
            case "can": WriteCan(a, v); return;
            case "adc": if (a == 0x48) v &= ~0x80u; break;    // calibration is finished at once
            case "etc":
                if (a == 4 || a == 8) { mem[a / 4] &= ~v; IRQ.Set(mem[1] != 0); return; }
                break;
            case "ccm":
                if (a == 0x14 && (v & 1 << 25) == 0 && (mem[a / 4] & 1 << 25) != 0 && (mem[0x10 / 4] & 7) != 1) World.Error("the core's clock is not divided");
                break;
            case "analog":
                if ((a == 0x10 || a == 0x30) && v != mem[a / 4]) World.Error("the clock of the flash was changed");
                break;
            }
            mem[a / 4] = v;
        }

        // ---- pins
        uint Port()
        {
            uint v = World.Out[number] & World.Dir[number];
            foreach (var p in World.Pin)
                if (p.Value[0] == number && (World.Dir[number] >> p.Value[1] & 1) == 0 && World.Input(p.Key)) v |= 1u << p.Value[1];
            return v;
        }
        void WriteGpio(long a, uint v)
        {
            World.Supply();
            uint before = World.Out[number];
            if (a == 0) World.Out[number] = v;
            if (a == 4) World.Dir[number] = v;
            if (a == 0x84) World.Out[number] |= v;
            if (a == 0x88) World.Out[number] &= ~v;
            uint fell = before & ~World.Out[number];
            foreach (string s in new[] { "ICM_CS", "TC_CS", "RTD_CS", "ADC_CS" }) {
                int[] p = World.Pin[s];
                if (p[0] == number && (fell >> p[1] & 1) != 0) Selected[s] = 0;
            }
        }
        static readonly Dictionary<string, int> Selected = new Dictionary<string, int>();      // bytes since the select

        // ---- SPI
        Chip[] chips;
        readonly Queue<uint> rx = new Queue<uint>();
        uint ReadSpi(long a)
        {
            if (a == 0x5C) return (uint)rx.Count << 16;
            if (a == 0x70) return rx.Count == 0 ? 2u : 0;
            if (a == 0x74) { if (rx.Count == 0) { World.Error("SPI: read without data"); return 0; } return rx.Dequeue(); }
            return mem[a / 4];
        }
        void WriteSpi(long a, uint v)
        {
            if (a == 0x10) { if ((v & 0x200) != 0) rx.Clear(); mem[4] = v & 0xCFF; return; }
            if (a == 0x60 && (mem[4] & 1) == 0) return;          // only taken while the unit is on
            mem[a / 4] = v;
            if (a != 0x64) return;
            if ((mem[4] & 1) == 0 || (mem[0x24 / 4] & 1) == 0) { World.Error("SPI: off or not master"); return; }
            uint tcr = mem[0x60 / 4], ccr = mem[0x40 / 4];
            double hz = 132e6 / (1 << (int)(tcr >> 27 & 7)) / ((ccr & 255) + 2);
            Chip c = null;
            foreach (Chip x in chips)
                if (World.IsOutput(x.Name) && !World.Driven(x.Name)) { if (c != null) World.Error("SPI: two chips selected"); c = x; }
            if ((tcr & 0xFFF) != 7) World.Error("SPI: frame size");
            if (c == null) { World.Error("SPI: no chip selected"); rx.Enqueue(0xFF); return; }
            if ((c.Modes >> (int)(tcr >> 30) & 1) == 0) World.Error("SPI: wrong mode for " + c.Name);
            if (hz > c.MaxHz || hz < 1e6) World.Error("SPI: " + hz.ToString("F0") + " Hz for " + c.Name);
            if (rx.Count >= 16) { World.Error("SPI: FIFO full"); return; }
            int n = Selected.ContainsKey(c.Name) ? Selected[c.Name] : 0;
            Selected[c.Name] = n + 1;
            rx.Enqueue(c.Exchange((byte)v, n));
        }

        // ---- I2C with its chips
        public static byte[] Eeprom = Enumerable.Repeat((byte)0xFF, 32768).ToArray();
        public static int PageWrites;
        public static bool NoEeprom, StuckBus;
        static double busyUntil = -1;
        int slave = -1, count, pointer;
        bool nack;
        readonly List<byte> page = new List<byte>();
        uint ReadI2c(long a)
        {
            if (a == 0x5C) return nack ? 1u : 0;
            if (a == 0x70) return rx.Count == 0 ? 0x4000u : rx.Dequeue();
            return mem[a / 4];
        }
        void Finish()
        {
            if (slave == 0x50 && page.Count > 0) {           // a page write goes round inside of the page
                for (int i = 0; i < page.Count; i++) Eeprom[(pointer & ~63) | (pointer + i & 63)] = page[i];
                if (page.Count > 64) World.Error("EEPROM: more than a page");
                busyUntil = World.Now + 0.004;
                PageWrites++;
            }
            page.Clear();
        }
        void WriteI2c(long a, uint v)
        {
            if (a == 0x10) { if ((v & 0x200) != 0) rx.Clear(); if ((v & 0x100) != 0) nack = false; if ((v & 2) != 0) { mem[5] = 0; slave = -1; } mem[4] = v & 0xCFF; return; }
            if (a == 0x14) { mem[5] &= ~v; if ((v & 0x400) != 0) nack = false; return; }
            if (a != 0x60) { mem[a / 4] = v; return; }
            if ((mem[4] & 1) == 0) { World.Error("I2C: off"); return; }
            double hz = 60e6 / (1 << (int)(mem[0x24 / 4] & 7)) / ((mem[0x48 / 4] & 63) + (mem[0x48 / 4] >> 8 & 63) + 2);
            if (hz < 90e3 || hz > 480e3) World.Error("I2C: " + hz.ToString("F0") + " Hz");
            uint cmd = v >> 8 & 7;
            byte b = (byte)v;
            if (nack) return;
            if ((mem[5] & 0x3C00) != 0) return;
            if (cmd == 4) {
                Finish2(true);
                slave = b >> 1;
                bool there = number == 1 ? slave == 0x50 && !NoEeprom && World.Now >= busyUntil : slave == 0x62 || slave == 0x76;
                if (!there) { mem[5] |= 0x600; slave = -1; return; }     // the unit stops by itself
                count = 0;
            } else if (cmd == 0) {
                if (slave < 0) { World.Error("I2C: data without start"); return; }
                Take(b);
            } else if (cmd == 1) {
                for (int i = 0; i <= b; i++) rx.Enqueue(Give());
            } else if (cmd == 2) {
                Finish2(false);
                mem[5] |= 0x200;
            }
        }
        void Finish2(bool again) { if (slave == 0x50 && !again) Finish(); page.Clear(); if (!again) slave = -1; }
        byte[] air = AirRegisters();
        static byte[] AirRegisters()
        {
            var r = new byte[128];
            // identity and the constants of the test in tests/host/test_sense.c
            var c = new byte[21];
            c[0] = 0x10; c[1] = 0x70; c[2] = 0x50; c[3] = 0x4A; c[12] = 0x30; c[6] = 0x40; c[8] = 0x40;
            r[0] = 0x60;
            Array.Copy(c, 0, r, 0x31, 21);
            r[7] = 0xB8; r[8] = 0x97; r[9] = 0x85;           // 25 degrees, 98304 Pa
            return r;
        }
        void Take(byte b)
        {
            count++;
            if (slave == 0x50) {
                if (count == 1) pointer = b << 8;
                else if (count == 2) pointer |= b;
                else page.Add(b);
            } else if (count == 1) pointer = b;
            else if (slave == 0x76 && pointer < 128 && pointer != 0x7E) air[pointer++] = b;
        }
        byte Give()
        {
            if (slave == 0x50) return Eeprom[pointer++ & 32767];
            if (slave == 0x76) return air[pointer++ & 127];
            World.Supply();
            int v = (int)(World.Battery * 6.2 / 1006.2 / 0.25 * 27500), i = (int)(2.5 / 90 * 27500);
            uint w = pointer == 0x2A ? (uint)(ushort)v | (uint)(ushort)i << 16 : 0;
            return (byte)(w >> 8 * count++);
        }

        // ---- CAN
        public static Unit Can;
        public static List<string> Sent = new List<string>();
        public static bool Alone;                            // nobody acknowledges
        readonly Queue<uint[]> incoming = new Queue<uint[]>();
        public string CanKbit()
        {
            uint c = mem[1];
            double n = 1 + (c & 7) + 1 + (c >> 19 & 7) + 1 + (c >> 16 & 7) + 1, f = 24000.0 / ((c >> 24) + 1) / n;
            return f.ToString("F1", CultureInfo.InvariantCulture) + " kbit/s, sample at " + (100 * (n - 1 - (c >> 16 & 7)) / n).ToString("F0") + " %";
        }
        void Boxes() { for (int i = 0x80 / 4; i < 0x480 / 4; i++) mem[i] = 0xDEADBEEF; }       // memory without a reset value
        void CanIrq() { IRQ.Set((mem[12] & mem[10]) != 0); }
        void WriteCan(long a, uint v)
        {
            bool frozen = (mem[0] & 0x01000000) != 0;
            if (a == 0) {
                uint m = v & 0xF6FFFFFF & ~0x00100000u & ~0x02000000u;
                if ((v & 0x02000000) != 0) { m = 0x5980000F; mem[10] = 0; mem[12] = 0; }
                if ((m & 0x80000000) != 0) m |= 0x08100000;
                else if ((m & 0x50000000) == 0x50000000) m |= 0x09000000;
                mem[0] = m;
                return;
            }
            if (a == 0x30) { mem[12] &= ~v; if ((v & 32) != 0) NextIn(); CanIrq(); return; }
            if ((a == 4 || a == 0x34 || a == 0x48 || a == 0x10) && !frozen) World.Error("CAN: register " + a.ToString("X") + " written while running");
            if (a >= 0x80 && a < 0xE0 && !frozen) World.Error("CAN: the receive FIFO was written");
            mem[a / 4] = v;
            if (a == 0x28) CanIrq();
            if (a >= 0x100 && a < 0x480 && a % 16 == 0 && !frozen && (mem[0] & 0x80000000) == 0) {
                int box = (int)(a - 0x80) / 16;
                if ((v >> 24 & 15) == 12) {
                    uint id = mem[a / 4 + 1], len = v >> 16 & 15;
                    bool ext = (v & 1 << 21) != 0;
                    var s = new StringBuilder((ext ? id & 0x1FFFFFFF : id >> 18 & 0x7FF).ToString("X") + (ext ? "x" : "") + "#");
                    for (int i = 0; i < len; i++) s.Append((mem[a / 4 + 2 + i / 4] >> 24 - 8 * (i % 4) & 255).ToString("X2"));
                    if (Alone) return;
                    machine.ScheduleAction(TimeInterval.FromMicroseconds(250), delegate {
                        if ((mem[a / 4] >> 24 & 15) != 12) return;
                        Sent.Add(s.ToString());
                        mem[a / 4] = mem[a / 4] & 0xF0FFFFFF | 0x08000000;
                        mem[12] |= 1u << box;
                        CanIrq();
                    });
                } else if ((v >> 24 & 15) == 9) { mem[12] |= 1u << box; CanIrq(); }
            }
        }
        public void Inject(uint id, bool ext, byte[] d)
        {
            var b = new uint[4];
            b[0] = (uint)d.Length << 16 | (ext ? 3u << 21 : 0);
            b[1] = ext ? id : id << 18;
            for (int i = 0; i < d.Length; i++) b[2 + i / 4] |= (uint)d[i] << 24 - 8 * (i % 4);
            incoming.Enqueue(b);
            if ((mem[12] & 32) == 0) NextIn();
            CanIrq();
        }
        void NextIn()
        {
            if (incoming.Count == 0) return;
            uint[] b = incoming.Dequeue();
            for (int i = 0; i < 4; i++) mem[0x80 / 4 + i] = b[i];
            mem[12] |= 32;
        }

        // ---- timers
        LimitTimer dog, pit, pwm;
        public static long Edges;
        void Pit() { IRQ.Set((mem[0x10C / 4] & 1) != 0 && (mem[0x108 / 4] & 2) != 0); }
        void WritePit(long a, uint v)
        {
            if (a == 0x10C) { mem[a / 4] &= ~v; Pit(); return; }
            mem[a / 4] = v;
            if (a == 0x100) pit.Limit = (ulong)v + 1;
            if (a == 0x108) { pit.Enabled = (v & 1) != 0; Pit(); }
        }

        // ---- PWM, crossbar, ADC trigger
        public static Unit[] Pwm = new Unit[4];
        public static Unit Etc, Xbar;
        void RunPwm(ushort v)
        {
            bool on = (v >> 8 & 8) != 0;
            if ((v & 15) != 0) {
                int half = R16(0x0E) + 1;
                for (int k = 0; k < 3; k++) {
                    int a = (short)R16(0x60 * k + 0x12), b = (short)R16(0x60 * k + 0x16);
                    nextUp[k] = a == 0x7FFF ? 2 : (a + half) / (2.0 * half);
                    nextDown[k] = a == 0x7FFF ? 2 : (b + half) / (2.0 * half);
                }
                loaded = true;
            }
            W16(0x188, v & 0xF00u);                          // load is finished at once
            if (on) {
                ulong period = 2u * ((uint)R16(0x0E) + 1);
                if (pwm.Limit != period) pwm.Limit = period;
            }
            if (pwm.Enabled != on) pwm.Enabled = on;
        }
        public void TripInput(int faults) { W16(0x18E, R16(0x18E) | (uint)faults); tripped = true; }
        bool tripped, loaded;
        double[] up = new double[3], down = new double[3], nextUp = new double[3], nextDown = new double[3];
        int legs = 7, planned;                               // off now, and after the switch-over
        double periodStart, forceAt = -1;                    // time of the switch-over
        static readonly int[] ForceInput = { 39, 51, 58, 65 };
        int Legs() { uint m = R16(0x182), o = R16(0x180); return (int)((m >> 8 | m >> 4 | ~(o >> 8) | ~(o >> 4)) & 7); }
        // Called by the timer that is connected to the FORCE input of this unit
        public void PlanForce(double seconds) { forceAt = seconds < 0 ? -1 : World.Now + seconds; }
        void WriteMask(uint v)
        {
            if ((v & 0xF000) != 0) { legs = Legs(); forceAt = -1; }
            planned = Legs();
        }
        void WriteTimer(long a, uint v)                      // QTimer3: channel at 0x20 * n, output through the crossbar
        {
            int c = (int)(a / 0x20);
            if (a % 0x20 != 0x0C || c > 3) return;
            for (int k = 0; k < 4; k++) {
                int o = ForceInput[k];
                if (((uint)Xbar.R16(o / 2 * 2) >> 8 * (o & 1) & 127) != 32 + c) continue;
                bool runs = v >> 13 == 1 && (R16(0x1E) >> c & 1) != 0;
                Pwm[k].PlanForce(runs ? R16(0x20 * c) * (double)(1 << (int)(v >> 9 & 7)) / 132e6 : -1);
            }
        }
        bool Drives() { return pwm.Enabled && legs != 7 && !tripped; }
        void Period()
        {
            Motor m = number == 4 ? null : World.Motors[number - 1];
            if (m == null) return;
            int half = R16(0x0E) + 1;
            World.Supply();
            if (legs != 7 && World.Gate < 11) World.Error("PWM without gate supply");
            double now = World.Now, length = 2.0 * half / 132e6, start = now - length;
            bool external = (R16(0x04) >> 3 & 7) == 6;
            Func<double, int> mask = delegate(double t) {
                if (external && forceAt >= 0 && start + t >= forceAt) { legs = planned; forceAt = -1; }
                return tripped ? 7 : legs;
            };
            m.Period(length, m.Name == "ST" ? Math.Max(World.V28 - 0.8, 0) : World.V28, up, down, mask,
                ((short)R16(0x60 * 3 + 0x1A) + half) / (2.0 * half));
            if (loaded) {                                    // values of LDOK count from the next period on
                nextUp.CopyTo(up, 0); nextDown.CopyTo(down, 0);
                loaded = false;
            }
            for (int t = 0; t < 4; t++) {
                int output = 103 + t;
                uint input = (uint)(Xbar.R16(output / 2 * 2) >> 8 * (output & 1)) & 127;
                if (input == 40 + 4 * (number - 1) + 3) Etc.Convert(t);
            }
        }
        void Convert(int t)
        {
            if ((mem[0] >> t & 1) == 0) return;
            for (int adc = 0; adc < 2; adc++) {
                int at = (0x10 + 0x28 * (t + 4 * adc)) / 4;
                uint n = (mem[at] >> 8 & 7) + 1;
                for (int k = 0; k < n; k++) {
                    uint chain = mem[at + 2 + k / 2] >> 16 * (k % 2);
                    string key = (adc + 1) + "." + (chain & 15), name;
                    if (!World.Adc.TryGetValue(key, out name)) { World.Error("ADC" + key + " is not connected"); continue; }
                    uint v = (uint)Math.Max(0, Math.Min(4095, World.Voltage(name) / 3.3 * 4096));
                    mem[at + 6 + k / 2] = k % 2 == 0 ? mem[at + 6 + k / 2] & 0xFFFF0000 | v : mem[at + 6 + k / 2] & 0xFFFF | v << 16;
                    if ((chain >> 13 & 3) == 1) mem[1] |= 1u << t + 4 * adc;
                }
            }
            IRQ.Set(mem[1] != 0);
        }

        // ---- for the test script
        public void Pins(string list) { foreach (string s in list.Split(',')) { var x = s.Split('='); var y = x[1].Split('.'); World.Pin[x[0]] = new[] { int.Parse(y[0]), int.Parse(y[1]) }; } }
        public void Channels(string list) { foreach (string s in list.Split(',')) { var x = s.Split('='); World.Adc[x[0]] = x[1]; } }
        public void Set(string name, double v)
        {
            switch (name) {
            case "battery": World.Battery = v; break;
            case "rpm": World.EngineRpm = v; World.Motors[2].W = v * 2 * Math.PI / 60; break;
            case "egt": World.Egt = v; break;
            case "ohm": World.Ohm = v; break;
            case "throttle": World.Throttle = v; break;
            case "short": World.Short = v > 0; break;
            case "open_tc": Max31856.Open = v > 0; break;
            case "no_eeprom": NoEeprom = v > 0; break;
            case "alone": Alone = v > 0; break;
            case "trip_pump": Pwm[1].TripInput((int)v); break;
            case "esc_pump": World.Motors[1].Esc = v > 0; break;
            }
        }
        public void Low(string pin, bool low) { if (low) World.Low.Add(pin); else World.Low.Remove(pin); }
        public string State()
        {
            World.Supply();
            var s = new StringBuilder();
            foreach (string p in new[] { "PRECHARGE", "MAIN_SW_EN", "GATE_12V_EN", "FUEL_VALVE", "IGNITION", "ESP_EN", "ESP_BOOT", "CAN_STB", "BK_H1", "BK_L1", "BK_H2", "BK_L2" })
                s.Append(p + "=" + (World.IsOutput(p) ? (World.Driven(p) ? "1" : "0") : "z") + " ");
            s.Append(string.Format(CultureInfo.InvariantCulture, "V28={0:F1} starter={1:F0} pump={2:F0} separator={3:F0} ", World.V28, World.Motors[2].Rpm, World.Motors[1].Rpm, World.Motors[0].Rpm));
            s.Append("bridges=" + (Pwm[2].Drives() ? "1" : "0") + (Pwm[1].Drives() ? "1" : "0") + (Pwm[0].Drives() ? "1" : "0") + " ");
            s.Append("edges=" + Edges + " pages=" + PageWrites + " lost=" + Icm.Lost + " time=" + World.Now.ToString("F3", CultureInfo.InvariantCulture));
            return s.ToString();
        }
        public string Problems() { string s = string.Join("; ", World.Errors); World.Errors.Clear(); return s == "" ? "none" : s; }
        public string CanSent() { string s = string.Join(" ", Sent); Sent.Clear(); return s; }
        public void CanIn(string frame)
        {
            var x = frame.Split('#');
            bool ext = x[0].EndsWith("x");
            Can.Inject(Convert16(x[0].TrimEnd('x')), ext, Enumerable.Range(0, x[1].Length / 2).Select(i => (byte)Convert16(x[1].Substring(2 * i, 2))).ToArray());
        }
        static uint Convert16(string s) { return uint.Parse(s, NumberStyles.HexNumber); }
        public string CanSpeed() { return Can.CanKbit(); }

        readonly IMachine machine;
        readonly string kind;
        readonly int number;
        readonly uint[] mem = new uint[0x1000];
    }
}
