/*
 * Boards V7 and V6.1 for the simulator Renode: the units of the RT1064 that Renode does not have, the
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
using Antmicro.Renode.Peripherals.CPU;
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
        public static bool V61;                              // one shunt per pump, no main switch, no converter

        public static void Error(string s) { if (Errors.Count < 20 && !Errors.Contains(s)) Errors.Add(s); }
        public static bool Driven(string name)
        {
            int[] p = Pin[name];
            return (Dir[p[0]] >> p[1] & 1) != 0 && (Out[p[0]] >> p[1] & 1) != 0;
        }
        public static bool IsOutput(string name) { int[] p = Pin[name]; return (Dir[p[0]] >> p[1] & 1) != 0; }

        // ---- supply: battery, precharge through resistors, main switch
        public static double Battery = 25.0, V28, GateSince = -1, last;
        public static bool Short, BatteryLost;
        public static double VBus, Load;                     // 100 V side; current taken from the 28 V side
        public static double LabVolts, LabAmps;              // a laboratory supply at the 100 V side
        static bool closed;
        public static double Terminal { get { return V61 || Driven("MAIN_SW_EN") ? V28 : Battery; } }
        public static void Supply()
        {
            double dt = Now - last;
            if (V61) {
                last = Now;
                V28 = Short ? 0.5 : BatteryLost ? V28 * Math.Exp(-dt / 0.01) : Battery;
                VBus = Math.Max(VBus * Math.Exp(-dt / 0.1), V28 - 0.8);          // through the diode of the converter
                if (!Driven("GATE_10V_EN")) GateSince = -1;
                else if (GateSince < 0) GateSince = Now;
                return;
            }
            bool main = Driven("MAIN_SW_EN");
            last = Now;
            if (main && !closed && V28 < Battery - 2.5) Error("main switch closed onto " + V28.ToString("F1") + " V");
            closed = main;
            if (!Unit.StageRuns) VBus = Math.Max(VBus * Math.Exp(-dt / 10), V28 - 0.8);
            if (Short) V28 = 0.5;
            else if (main) { if (!Unit.StageRuns) V28 = Battery; }       // otherwise: Unit.Stage()
            else if (Driven("PRECHARGE")) V28 += (Battery - 0.2 - V28) * (1 - Math.Exp(-dt / 0.15));
            else V28 *= Math.Exp(-dt / 2.0);
            if (!Driven("GATE_12V_EN")) GateSince = -1;
            else if (GateSince < 0) GateSince = Now;
        }
        public static double Gate { get { return V61 ? (GateSince >= 0 && Now - GateSince > 0.01 ? Math.Min(10.0, V28 - 0.5) : 0.0) : GateSince >= 0 && Now - GateSince > 0.01 && V28 > 14 ? 12.0 : 0.0; } }

        public static bool Input(string name)
        {
            if (Low.Contains(name)) return false;
            if (name == "PG_12V") return Gate > 11;
            if (name == "TRIP_12V") return Gate > 10;
            if (name == "TRIP_OV") return VBus < 110 && V28 < 33;
            if (name == "TRIP_BK") return Math.Max(Unit.Coil[0], Unit.Coil[1]) < 32;
            if (name == "TRIP_REV") return Math.Min(Unit.Coil[0], Unit.Coil[1]) > -6;
            if (name.StartsWith("FUSE_")) return V28 > 5;
            return true;
        }

        // ---- engine and motors
        public static double GeneratorPerRpm = 0.65e-3;      // 78 V at 120000 RPM without load
        public static double EngineRpm, Egt = 21.0, Ohm = 107.79, Pascal, Throttle = 3.0;
        // V6.1: thermocouple type K at an amplifier. Its wires end on the board, which has the temperature that the ICM tells
        public const double BoardCelsius = 10 / 2.07 + 25;
        public static double CitGain = 285;                  // as drawn
        static readonly double[] typeK = { 0, 4.096, 8.138, 12.209, 16.397, 20.644, 24.905, 29.129, 33.275, 37.326, 41.276, 45.119, 48.838 };
        static double TypeK(double t) { int k = Math.Max(0, Math.Min(11, (int)(t / 100))); return typeK[k] + (typeK[k + 1] - typeK[k]) * (t / 100 - k); }
        static double Clip(double v) { return Math.Max(0, Math.Min(3.3, v)); }
        public static Motor[] Motors = { new Motor(2, "SP", 0.05, 30e-6, 0.001, 2e-6, 4), new Motor(1, "FP", 0.05, 30e-6, 0.001, 1e-6, 4),
            new Motor(0, "ST", 0.05, 30e-6, 0.002, 2e-5, 1) };

        public static double Voltage(string signal)
        {
            foreach (var m in Motors)
                if (signal.StartsWith(m.Name + "_"))
                    return m.Voltage(signal.Substring(3));
            Supply();
            if (V61) {
                double r = Ohm * 1000 / (Ohm + 1000);
                switch (signal) {
                case "V_28": return V28 * 6.8 / 106.8;
                case "V_BUS": return VBus * 3 / 103;
                case "EGT": return Max31856.Open ? 3.3 : Clip(83 * (TypeK(Egt) - TypeK(BoardCelsius) + 0.1) / 1000);
                case "CIT": return Clip(3.3 * CitGain * r / (r + 3322));
                case "THROTTLE": return Throttle * 2.2 / 12.2;
                default: Error(signal + " is not connected"); return 0;
                }
            }
            switch (signal) {
            case "V_BUS": return Math.Max(VBus, 0) * 2.2 / 102;
            case "BK_I1": return 1.65 + 20 * 0.001 * Unit.Coil[0];       // + of the amplifier at the inductor
            case "BK_I2": return 1.65 + 20 * 0.001 * Unit.Coil[1];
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
        public double BusAmps;                               // taken from its supply, mean value of a period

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

        // The engine turns it: a generator on the bridge. gates(t): bits 0..2 low sides, 3..5 high sides. The sample is at the end
        public double Backward, Lost, Alone;                 // worst current against a diode; heat of the bridge, and with the diodes alone, J
        public double[] Conduct = new double[2];             // time of the diodes and of the MOSFETs
        public void Clear() { Backward = Lost = Alone = Conduct[0] = Conduct[1] = 0; }
        public void Generate(double period, double vb, Func<double, int> gates)
        {
            const int n = 100;
            const double generator = 0.02;                   // Ohm, one phase
            double dt = period / n, taken = 0, size = World.GeneratorPerRpm * World.EngineRpm / Math.Sqrt(3);
            W = World.EngineRpm * 2 * Math.PI / 60;
            var open = new bool[3];
            for (int t = 0; t < n; t++) {
                int g = gates((t + 0.5) * dt), joined = 0, hi = 0, lo = 0;
                double mid = 0, sum = 0;
                Theta = Math.IEEERemainder(Theta + W * pp * dt, 2 * Math.PI);
                for (int k = 0; k < 3; k++) {
                    bool low = (g >> k & 1) != 0, high = (g >> k + 3 & 1) != 0;
                    double drop = 0.7 + 0.004 * Math.Abs(i[k]);
                    e[k] = -size * Math.Sin(Theta - k * 2.0943951);
                    if (low && high) World.Error("starter: both MOSFETs of a phase on");
                    open[k] = false;
                    if (low) v[k] = -0.0085 * i[k];
                    else if (high) v[k] = vb - 0.0085 * i[k];
                    else if (i[k] > 0) v[k] = -drop;
                    else if (i[k] < 0) v[k] = vb + drop;
                    else open[k] = true;
                    if (low) Backward = Math.Max(Backward, -i[k]);
                    if (high) Backward = Math.Max(Backward, i[k]);
                    if (high || (!low && i[k] < 0)) taken += i[k];
                    Lost += (low || high ? 0.0085 * i[k] * i[k] : drop * Math.Abs(i[k])) * dt;
                    Alone += drop * Math.Abs(i[k]) * dt;
                    if (i[k] != 0) Conduct[low || high ? 1 : 0] += dt;
                    if (!open[k]) { mid += v[k] - e[k]; joined++; }
                    if (e[k] > e[hi]) hi = k;
                    if (e[k] < e[lo]) lo = k;
                }
                if (joined < 2) {
                    // The dividers pull the generator to ground, the lowest phase hangs at a diode
                    mid = joined == 1 ? mid : Math.Max(-e[lo] - 0.7, 0);
                    for (int k = 0; k < 3; k++) if (!open[k]) i[k] = 0; else v[k] = e[k] + mid;
                    if (joined == 0 && e[hi] - e[lo] > vb + 1.4) { i[hi] = -1e-6; i[lo] = 1e-6; }
                } else {
                    mid /= joined;
                }
                for (int k = 0; k < 3; k++) {
                    if (open[k]) {
                        v[k] = e[k] + mid;
                        if (joined > 0 && v[k] > vb + 0.7) i[k] = -1e-6;
                        else if (joined > 0 && v[k] < -0.7) i[k] = 1e-6;
                    } else if (joined > 1) {
                        double was = i[k];
                        i[k] += (v[k] - e[k] - mid - generator * i[k]) / l * dt;
                        if (was * i[k] < 0 && (g >> k & 9) == 0) i[k] = 0;             // a diode does not conduct backward
                    }
                    sum += i[k];
                }
                joined = i.Count(x => x != 0);
                for (int k = 0; k < 3; k++) if (i[k] != 0) i[k] -= sum / joined;
            }
            for (int k = 0; k < 3; k++) { volt[k] = v[k]; shunt[k] = v[k] < 0.5 * vb ? i[k] : 0; }
            BusAmps = taken / n;
        }

        // One PWM period, which starts and ends in the middle of the low sides' time. mask(t): the legs that are off
        public void Period(double period, double vb, double[] up, double[] down, Func<double, int> mask, double sample)
        {
            if (Name == "ST" && World.EngineRpm > 0) W = World.EngineRpm * 2 * Math.PI / 60;       // cranking
            const int n = 60;
            var high = new double[3];
            var off = new bool[3];
            double taken = 0;
            int at = Math.Min((int)(sample * n), n - 1);
            for (int t = 0; t < n; t++) {
                double p0 = (double)t / n, p1 = (t + 1.0) / n;
                int m = mask(p1 * period);
                for (int k = 0; k < 3; k++) {
                    off[k] = (m >> k & 1) != 0;
                    high[k] = Math.Max(Math.Min(p1, down[k]) - Math.Max(p0, up[k]), 0) * n;
                }
                Tick(period / n, vb, high, off);
                for (int k = 0; k < 3; k++) taken += off[k] ? Math.Min(i[k], 0) : high[k] * i[k];
                if (t != at) continue;
                for (int k = 0; k < 3; k++) { volt[k] = v[k]; shunt[k] = v[k] < 0.5 * vb ? i[k] : 0; }
            }
            BusAmps = taken / n;
        }
        // One shunt: from one moment of a PWM period to another, both as parts of it. At its end are the samples
        public double Dc;                                    // from the supply through the bridge to ground, now
        public void Advance(double from, double to, double period, double vb, double[] up, double[] down, double dead, Func<double, int> mask)
        {
            // During the dead time (part of the period) the current flows through a diode: out of the bridge
            // through the low one, so the pulse begins later, into it through the high one, so it ends later
            bool rests = mask(to * period) == 7 && i[0] == 0 && i[1] == 0 && i[2] == 0;
            int n = rests ? 1 : Math.Max(1, (int)Math.Ceiling((to - from) * 200));
            var high = new double[3];
            var off = new bool[3];
            double[] rise = new double[3], fall = new double[3];
            for (int t = 0; t < n; t++) {
                double p0 = from + (to - from) * t / n, p1 = from + (to - from) * (t + 1) / n;
                int m = mask(p1 * period);
                Dc = 0;
                for (int k = 0; k < 3; k++) {
                    off[k] = (m >> k & 1) != 0;
                    rise[k] = i[k] > 0 ? up[k] + dead : up[k];
                    fall[k] = i[k] > 0 ? down[k] : down[k] + dead;
                    high[k] = Math.Max(Math.Min(p1, fall[k]) - Math.Max(p0, rise[k]), 0) / (p1 - p0);
                }
                Tick((p1 - p0) * period, vb, high, off);
                for (int k = 0; k < 3; k++) Dc += off[k] ? Math.Min(i[k], 0) : p1 > rise[k] && p1 <= fall[k] ? i[k] : 0;
            }
        }
        readonly double[] dc = new double[2];
        public void Take(int which) { dc[which] = Dc; if (which == 1) for (int k = 0; k < 3; k++) volt[k] = v[k]; which61 = which; }
        int which61;
        double Voltage61(string s)
        {
            if (Name == "ST") {                              // only looked at, not driven
                if (World.EngineRpm <= 0) return 0;
                double size = World.GeneratorPerRpm * World.EngineRpm / Math.Sqrt(3), low = 1e9;
                for (int k = 0; k < 3; k++) { v[k] = -size * Math.Sin(2 * Math.PI * World.EngineRpm / 60 * World.Now - k * 2.0943951); low = Math.Min(low, v[k]); }
                for (int k = 0; k < 3; k++) volt[k] = v[k] - low - 0.7;
            }
            // Gain 10 at 10 mOhm, turned round. 10 k from the phase, 1 k to ground, 10 k to the star point
            if (s == "IDC") return Math.Max(0, Math.Min(3.3, 1.65 - 0.1 * dc[which61]));
            double star = (volt[0] + volt[1] + volt[2]) / 33;
            return Math.Max(0, Math.Min(3.3, s == "STAR" ? star : (volt["UVW".IndexOf(s[1])] + star) / 12));
        }
        public double Voltage(string s)
        {
            if (World.V61) return Voltage61(s);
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
                first = new LimitTimer(machine.ClockSource, 132000000, this, "first", 1000, workMode: WorkMode.OneShot, eventEnabled: true);
                second = new LimitTimer(machine.ClockSource, 132000000, this, "second", 1000, workMode: WorkMode.OneShot, eventEnabled: true);
                first.LimitReached += delegate { Sample(0); };
                second.LimitReached += delegate { Sample(1); };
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
            if (pwm != null) pwm.Enabled = first.Enabled = second.Enabled = false;
            legs = 7; forceAt = -1; loaded = false; Array.Clear(side, 0, 6);
            masked = 0xFF0; source = 0;
            for (int k = 0; k < 4; k++) held[k] = 0;
            if (kind == "pwm" && number == 4) { StageRuns = false; Coil[0] = Coil[1] = 0; Array.Clear(gate, 0, 4); Array.Clear(wish, 0, 4); }
            rx.Clear();
            tx.Clear(); enabled = key = open = false; flashBusy = -1;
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
                if (v == 0xAAAA && R16(2) == 0x5555 && dog.Enabled) Feed();
                W16(2, v);
                return;
            }
            if (kind == "pwm" && a == 0x18E) v = (ushort)(R16(a) & ~v & 0xFF);        // flags: 1 clears
            W16(a, v);
            if (kind == "wdog" && a == 0 && (v & 4) != 0 && !dog.Enabled) Feed();
            if (kind == "pwm" && a == 0x04 && (v & 0x40) != 0) source = R16(0x186) | R16(0x184) << 16;      // FORCE
            if (kind == "pwm" && a == 0x188) { if (number == 4) RunStage(v); else RunPwm(v); }
            if (kind == "pwm" && (a == 0x182 || a == 0x180)) WriteMask(a == 0x182 ? v : 0xF000u);
            if (kind == "timer") WriteTimer(a, v);
        }
        void Feed() { dog.Enabled = false; dog.Limit = ((ulong)(R16(0) >> 8) + 1) * 500; dog.ResetValue(); dog.Enabled = true; }    // a new time counts from here
        ushort Read16(long a) { return kind == "pwm" && a == 0x120 ? (ushort)(R16(0x0E) + 1 - (int)pwm.Value) : kind == "pwm" && a == 0x18E ? (ushort)(R16(a) & 0xFF | Faults() << 8) : R16(a); }
        public byte ReadByte(long a) { return (byte)(ReadDoubleWord(a & ~3) >> (int)(a % 4 * 8)); }
        public void WriteByte(long a, byte v) { World.Error("byte written to " + kind); }

        public uint ReadDoubleWord(long a)
        {
            switch (kind) {
            case "flash": return ReadFlash(a);
            case "gpio": return a == 0 ? World.Out[number] : (a == 4 ? World.Dir[number] : (a == 8 ? Port() : 0));
            case "analog": return a == 0 || a == 0x10 || a == 0x30 ? (mem[a / 4] & 0x7FFFFFFF) | ((mem[a / 4] & 0x2000) != 0 ? 0x80000000 : 0) : mem[a / 4];
            case "ccm": if (a == 0x48) return 0; break;
            case "pit": if (a == 0x104) return (uint)pit.Value; break;
            case "spi": return ReadSpi(a);
            case "i2c": return ReadI2c(a);
            case "can": if (a == 0x20) return 0; break;
            }
            return mem[a / 4];
        }

        public void WriteDoubleWord(long a, uint v)
        {
            switch (kind) {
            case "flash": WriteFlash(a, v); return;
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
                if (!World.Pin.ContainsKey(s)) continue;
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
            int v = (int)(World.Terminal * (World.V61 ? 8.2 / 1008.2 : 6.2 / 1006.2) / 0.25 * 27500), i = (int)(2.5 / 90 * 27500);
            uint w = pointer == 0x2A ? (uint)(ushort)v | (uint)(ushort)i << 16 : 0;
            return (byte)(w >> 8 * count++);
        }

        // ---- FlexSPI2 with the flash: commands by the command table, what a chip does with them
        public static int Erased, Programmed;
        readonly Queue<uint> tx = new Queue<uint>();
        double flashBusy = -1;
        bool enabled, key, open;
        uint ReadFlash(long a)
        {
            if (a == 0xE0) return 3;
            if (a == 0x14) return mem[5] | (tx.Count <= 254 ? 0x40u : 0);
            if (a == 0xF0) return rx.Count > 0 ? 1u : 0;
            if (a == 0x100) { if (rx.Count == 0) World.Error("flash: read without data"); return rx.Count > 0 ? rx.Peek() : 0; }
            return mem[a / 4];
        }
        void WriteFlash(long a, uint v)
        {
            if (a == 0) { mem[0] = v & ~1u; return; }
            if (a == 0x14) {
                mem[5] &= ~v;
                if ((v & 0x40) != 0) { tx.Enqueue(mem[0x180 / 4]); tx.Enqueue(mem[0x184 / 4]); }
                return;
            }
            if (a == 0x18) { key = v == 0x5AF05AF0; return; }
            if (a == 0x1C) { if (key) open = v == 2; key = false; return; }
            if (a >= 0x200 && !open) { World.Error("flash: the command table is locked"); return; }
            if (a >= 0x200 && a < 0x210) World.Error("flash: the command for reading was changed");
            if (a == 0xB8) { if ((v & 1) != 0) rx.Clear(); return; }
            if (a == 0xBC) { if ((v & 1) != 0) tx.Clear(); return; }
            if (a == 0xB0) { if ((v & 1) != 0) FlashCommand(mem[0xA0 / 4], (int)(mem[0xA4 / 4] & 0xFFFF), (int)(mem[0xA4 / 4] >> 16 & 15)); return; }
            mem[a / 4] = v;
        }
        void FlashCommand(uint at, int len, int sequence)
        {
            uint first = mem[0x200 / 4 + 4 * sequence], second = mem[0x204 / 4 + 4 * sequence];
            uint code = first & 0xFF, step = first >> 16;
            bool busy = World.Now < flashBusy, address = step == 0x0818;     // 24 bits over one line
            ICPUWithRegisters cpu = null;
            foreach (var c in machine.SystemBus.GetCPUs()) cpu = c as ICPUWithRegisters;
            uint pc = (uint)cpu.GetRegister(15).RawValue;
            if (pc >= 0x20000) World.Error("flash: the program runs from " + pc.ToString("X8") + " while the flash works");
            mem[5] |= 1;
            if ((first >> 8 & 0xFF) != 4) { World.Error("flash: no command"); mem[5] |= 8; return; }
            if (code == 5) { if (step != 0x2404 || len != 1) World.Error("flash: status"); rx.Enqueue((busy ? 1u : 0) | (enabled ? 2u : 0)); return; }
            if (busy) { World.Error("flash: command " + code.ToString("X2") + " while it works"); return; }
            if (code == 6) { if (step != 0) World.Error("flash: enable"); enabled = true; return; }
            if (!enabled || !address) { World.Error("flash: not enabled, or no address"); return; }
            enabled = false;
            if (at < 0x10000 || at >= 0x320000) World.Error("flash: address " + at.ToString("X"));
            if (code == 0x20 || code == 0xD8) {
                int size = code == 0x20 ? 4096 : 65536;
                machine.SystemBus.WriteBytes(Enumerable.Repeat((byte)0xFF, size).ToArray(), 0x70000000 + (at & ~(uint)(size - 1)));
                flashBusy = World.Now + (code == 0x20 ? 0.045 : 0.15);
                Erased++;
            } else if (code == 2) {
                if (second != 0x2004) World.Error("flash: page program");
                if (len == 0 || len > 256 || tx.Count != (len + 7) / 8 * 2) { World.Error("flash: " + len + " bytes, " + tx.Count + " words"); return; }
                uint page = 0x70000000 + (at & ~255u);
                byte[] now = machine.SystemBus.ReadBytes(page, 256);
                for (int i = 0; i < len; i++) now[at + i & 255] &= (byte)(tx.ElementAt(i / 4) >> 8 * (i % 4));
                tx.Clear();
                machine.SystemBus.WriteBytes(now, page);
                flashBusy = World.Now + 0.0007;
                Programmed++;
            } else World.Error("flash: unknown command " + code.ToString("X2"));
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
        LimitTimer dog, pit, pwm, first, second;
        public static long Edges;
        void Pit() { IRQ.Set((mem[0x10C / 4] & 1) != 0 && (mem[0x108 / 4] & 2) != 0); }
        void WritePit(long a, uint v)
        {
            if (a == 0x10C) { mem[a / 4] &= ~v; Pit(); return; }
            mem[a / 4] = v;
            if (a == 0x100) pit.Limit = (ulong)v + 1;
            if (a == 0x108) { if ((v & 1) != 0 && !pit.Enabled) { pit.ResetValue(); pit.Limit = (ulong)mem[0x100 / 4] + 1; } pit.Enabled = (v & 1) != 0; Pit(); }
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
                for (int k = 0; k < 3; k++)
                    for (int j = 0; j < 4; j++) next4[4 * k + j] = ((short)R16(0x60 * k + 0x12 + 4 * j) + half) / (2.0 * half);
                for (int k = 0; k < 2; k++) nextAt[k] = (short)R16(0x60 * (2 + k) + 0x1A) + half;
                loaded = true;
            }
            W16(0x188, v & 0xF00u);                          // load is finished at once
            if (on) {
                ulong period = 2u * ((uint)R16(0x0E) + 1);
                if (World.V61 && !pwm.Enabled) {             // the first period begins somewhere, that keeps the motors apart
                    int begin = (short)R16(2) + R16(0x0E) + 1;
                    pwm.Limit = period - (ulong)begin;
                    pwm.ResetValue();
                    past = begin / (double)period;
                    Take(true);
                } else if (!World.V61 && pwm.Limit != period) pwm.Limit = period;
            }
            if (pwm.Enabled != on) pwm.Enabled = on;
            if (!on) first.Enabled = second.Enabled = false;
        }

        // Trip pins reach the fault inputs through the crossbar. One that is not connected there reads
        // as low, and that is a trip
        static readonly int[] OwnFaults = { 35, 49, 56, 63 };
        static readonly Dictionary<uint, string> TripPins = new Dictionary<uint, string> {
            { 8, "TRIP_ST" }, { 6, "TRIP_FP" }, { 7, "TRIP_SP" }, { 9, "TRIP_BK" }, { 18, "TRIP_REV" }, { 14, "TRIP_OV" }, { 15, "TRIP_12V" } };
        int Faults()                                         // inputs that are bad now
        {
            int bad = 0;
            for (int f = 0; f < 4; f++) {
                int o = f < 2 ? OwnFaults[number - 1] + f : 35 + f;
                uint from = (uint)Xbar.R16(o / 2 * 2) >> 8 * (o & 1) & 127;
                string pin;
                bool high = from == 1 || (TripPins.TryGetValue(from, out pin) && World.Input(pin));
                if (high == ((R16(0x18C) >> 12 + f & 1) != 0)) bad |= 1 << f;
            }
            return bad;
        }
        readonly int[] held = new int[4];                    // faults that keep a submodule off
        void Look(int bad) { W16(0x18E, R16(0x18E) | (uint)bad); for (int k = 0; k < 4; k++) held[k] |= bad; }
        void PeriodEnd(int k, int bad)                       // FAUTO: by itself, otherwise when the flag is cleared
        {
            uint c = R16(0x18C), flags = R16(0x18E);
            for (int f = 0; f < 4; f++)
                if ((c >> 8 + f & 1) != 0 ? (bad >> f & 1) == 0 : (flags >> f & 1) == 0 && ((c >> 4 + f & 1) == 0 || (bad >> f & 1) == 0)) held[k] &= ~(1 << f);
        }
        bool Off(int k, int side) { return (held[k] & R16(0x60 * k + 0x2C) >> 4 * side & 15) != 0; }      // side 0: A, 1: B
        bool Tripped() { for (int k = 0; k < 3; k++) if (Off(k, 0) || Off(k, 1)) return true; return false; }
        int source;                                          // DTSRCSEL and SWCOUT as they were at the last FORCE
        uint masked = 0xFF0;
        // All low sides on by software
        bool Shorting() { return source == 0x888 && (masked & 0x070) == 0 && (R16(0x180) & 0x070) == 0x070 && !Tripped() && World.Gate > 10; }

        // ---- the converter at unit 4: submodules 0 and 1 with separate outputs, 2 and 3 start the ADCs
        public static bool StageRuns;
        public static double[] Coil = new double[2];
        public static double MaxV28, MaxVBus, MaxCoil, MinCoil;
        const int Slice = 825;                               // counts of 132 MHz
        int Step = 5;
        readonly int[] at4 = new int[4], seen4 = new int[4];     // counters, and up to where they were compared
        readonly int[][] use = { new int[6], new int[6], new int[6], new int[6] };       // INIT, VAL1..5 in use
        readonly bool[] wish = new bool[4], gate = new bool[4];                          // A0 B0 A1 B1: input of the driver, MOSFET
        readonly double[] sinceOff = new double[4], boot = new double[2];
        void Load(int k)
        {
            use[k][0] = (short)R16(0x60 * k + 2);
            for (int j = 1; j < 6; j++) use[k][j] = (short)R16(0x60 * k + 0x0A + 4 * j);
            W16(0x188, R16(0x188) & ~(1u << k));
        }
        void RunStage(uint v)
        {
            bool on = (v & 0xF00) != 0;
            W16(0x188, v & 0xF0F & ~(v >> 4 & 15));
            if (on && !pwm.Enabled) {
                for (int k = 0; k < 4; k++) { Load(k); at4[k] = seen4[k] = use[k][0]; }
                World.Supply();
                StageRuns = true;
                pwm.Limit = Slice;
            }
            if (pwm.Enabled != on) pwm.Enabled = on;
            StageRuns = on;
        }
        static bool Passed(int from, int to, int value) { return value >= from && value < to; }
        void Stage()
        {
            const double l = 22e-6;
            World.Supply();
            // Nothing to see while all is off
            bool idle = !Enumerable.Range(0, 4).Any(n => gate[n] || Out(n / 2, n % 2)) && Coil[0] == 0 && Coil[1] == 0 && World.V28 < World.VBus + 0.8 && World.LabVolts <= World.VBus;
            Step = idle ? 75 : 5;
            double dt = Step / 132e6;
            int bad = 0;
            bool battery = World.Driven("MAIN_SW_EN") && !World.Short, supply = World.Gate > 8;
            var convert = new List<int>();
            for (int t = 0; t < Slice; t += Step) {
                if (t % 25 == 0) {                           // the comparators need some 200 ns
                    bad = Faults();
                    if (bad != 0) Look(bad);
                }
                double toBus = 0, toOut = 0;
                for (int k = 0; k < 4; k++) {
                    int c = seen4[k], to = at4[k] + Step;
                    if (k < 2)
                        for (int side = 0; side < 2; side++) {
                            int rise = use[k][2 + 2 * side], fall = use[k][3 + 2 * side], n = 2 * k + side;
                            bool r = Passed(c, to, rise), f = Passed(c, to, fall);
                            if (r && f) wish[n] = rise > fall;
                            else if (r) wish[n] = true;
                            else if (f) wish[n] = false;
                        }
                    else if (Passed(c, to, use[k][4]) && (R16(0x60 * k + 0x2A) & 0x10) != 0) convert.Add(k);
                    at4[k] = seen4[k] = to;
                    if (at4[k] > use[k][1]) {
                        int over = at4[k] - use[k][1] - 1;
                        if ((R16(0x188) >> k & 1) != 0) Load(k);
                        seen4[k] = use[k][0];
                        at4[k] = use[k][0] + over;
                        if (k < 2) PeriodEnd(k, bad);
                    }
                }
                for (int k = 0; k < 2; k++) {
                    bool a = wish[2 * k] && Out(k, 0), b = wish[2 * k + 1] && Out(k, 1);
                    if (a && b) World.Error("converter: both MOSFETs of a phase on");
                    // The driver waits 200 ns after the other one has opened
                    gate[2 * k] = a && !b && !gate[2 * k + 1] && sinceOff[2 * k + 1] > 200e-9 && supply && boot[k] > 8.5;
                    gate[2 * k + 1] = b && !a && !gate[2 * k] && sinceOff[2 * k] > 200e-9 && supply;
                    if (a && supply && boot[k] < 8.5) World.Error("converter: no supply for the high side");
                    for (int n = 2 * k; n < 2 * k + 2; n++) sinceOff[n] = gate[n] ? 0 : sinceOff[n] + dt;
                    double i = Coil[k], sw;
                    bool diode = false;
                    if (gate[2 * k]) sw = World.VBus - 0.006 * i;
                    else if (gate[2 * k + 1]) sw = -0.006 * i;
                    else if (i > 0) { sw = -0.8; diode = true; }
                    else if (i < 0 || World.V28 > World.VBus + 0.8) { sw = World.VBus + 0.8; diode = true; }
                    else { sw = World.V28; diode = true; }
                    boot[k] = sw < 1 ? boot[k] + (11.3 - boot[k]) * dt / 22e-6 : boot[k] * (1 - dt / 0.05);
                    double next = i + (sw - World.V28 - 0.004 * i) / l * dt;
                    if (diode && i * next < 0) next = 0;
                    Coil[k] = next;
                    if (gate[2 * k] || (diode && i < 0)) toBus -= i;
                    toOut += i;
                    MaxCoil = Math.Max(MaxCoil, next);
                    MinCoil = Math.Min(MinCoil, next);
                }
                double lab = World.LabVolts > World.VBus ? Math.Min((World.LabVolts - World.VBus) / 0.05, World.LabAmps) : 0;
                World.VBus = Math.Max(0, World.VBus + (lab + toBus - World.Motors[2].BusAmps - World.VBus / 1e5) / 470e-6 * dt);
                if (battery) {
                    double from = World.BatteryLost ? 0 : (World.Battery - World.V28) / 0.012;
                    World.V28 = Math.Max(0, World.V28 + (toOut + from - (World.V28 > 5 ? World.Load : 0)) / 2.1e-3 * dt);
                }
                MaxV28 = Math.Max(MaxV28, World.V28);
                MaxVBus = Math.Max(MaxVBus, World.VBus);
                foreach (int k in convert) Trigger(k);
                convert.Clear();
            }
        }
        bool Out(int k, int side) { int bit = 8 - 4 * side + k; return (masked >> bit & 1) == 0 && (R16(0x180) >> bit & 1) != 0 && !Off(k, side); }
        // Trigger output of a submodule through the crossbar to the ADCs
        void Trigger(int k)
        {
            for (int t = 0; t < 8; t++) {
                int output = 103 + t;
                uint input = (uint)(Xbar.R16(output / 2 * 2) >> 8 * (output & 1)) & 127;
                if (input == 40 + 4 * (number - 1) + k) Etc.Convert(t);
            }
        }

        bool loaded;
        double[] up = new double[3], down = new double[3], nextUp = new double[3], nextDown = new double[3];
        double[] own = new double[12], next4 = new double[12];         // VAL2..5 of three legs, for separate outputs
        bool[] side = new bool[6];
        uint maskedBefore = 0xFF0;
        double maskAt;
        // Low sides 0..2 and high sides 3..5 at the time t of the last period, where one submodule does not tie its outputs together
        int Separate(double t, double length, double start, bool dead)
        {
            uint m = start + t < maskAt ? maskedBefore : masked;
            int step = (int)(t / length * 100);
            double p0 = step / 100.0, p1 = (step + 1) / 100.0;
            int g = 0;
            for (int k = 0; k < 3; k++)
                for (int j = 0; j < 2; j++) {
                    int n = j == 0 ? k + 3 : k;
                    double rise = own[4 * k + 2 * j], fall = own[4 * k + 2 * j + 1];
                    if (rise >= p0 && rise < p1) side[n] = true;
                    if (fall >= p0 && fall < p1) side[n] = false;
                    if (side[n] && !dead && (R16(0x180) >> (j == 0 ? 8 : 4) + k & 1) != 0 && (m >> (j == 0 ? 8 : 4) + k & 1) == 0) g |= 1 << n;
                }
            return g;
        }
        int legs = 7, planned;                               // off now, and after the switch-over
        double periodStart, forceAt = -1;                    // time of the switch-over
        static readonly int[] ForceInput = { 39, 51, 58, 65 };
        int Legs() { uint m = R16(0x182), o = R16(0x180); return (int)((m >> 8 | m >> 4 | ~(o >> 8) | ~(o >> 4)) & 7); }
        // Called by the timer that is connected to the FORCE input of this unit
        public void PlanForce(double seconds) { forceAt = seconds < 0 ? -1 : World.Now + seconds; }
        void WriteMask(uint v)
        {
            if ((v & 0xF000) != 0) { legs = Legs(); forceAt = -1; maskedBefore = World.Now - maskAt < 10e-6 ? maskedBefore : masked; maskAt = World.Now; masked = v & 0xFFF; }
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
        // ---- one shunt: in the pwm unit submodule 2 starts the first sample and 3 the second
        readonly int[] at = new int[2], nextAt = new int[2];     // counts from the beginning of the period
        double past;                                         // up to here the period is calculated
        void Take(bool fresh)                                // at the beginning of a period
        {
            if (loaded) {
                nextUp.CopyTo(up, 0); nextDown.CopyTo(down, 0); nextAt.CopyTo(at, 0);
                loaded = false;
            }
            int now = (int)(past * 2 * (R16(0x0E) + 1) + 0.5);
            var t = new[] { first, second };
            for (int k = 0; k < 2; k++) {
                t[k].Enabled = false;
                if (at[k] <= now) { if (!fresh) World.Error("a sample at the beginning of the period"); continue; }
                t[k].Limit = (ulong)(at[k] - now);
                t[k].ResetValue();
                t[k].Enabled = true;
            }
        }
        void Catch(double to)
        {
            double length = 2.0 * (R16(0x0E) + 1) / 132e6, start = World.Now - to * length;
            bool external = (R16(0x04) >> 3 & 7) == 6;
            World.Supply();
            if (legs != 7 && World.Gate < 9) World.Error("PWM without gate supply");
            World.Motors[number - 1].Advance(past, to, length, World.V28, up, down, (R16(0x30) / 132e6 + 200e-9) / length, delegate(double t) {
                if (external && forceAt >= 0 && start + t >= forceAt) { legs = planned; forceAt = -1; }
                return World.Gate < 8 ? 7 : legs;
            });
            past = to;
        }
        void Sample(int which)
        {
            Catch(at[which] / (2.0 * (R16(0x0E) + 1)));
            World.Motors[number - 1].Take(which);
            if ((R16(0x60 * (2 + which) + 0x2A) & 0x10) != 0) Trigger(2 + which);
        }
        void PeriodOne()
        {
            Catch(1);
            past = 0;
            ulong full = 2u * ((uint)R16(0x0E) + 1);
            if (pwm.Limit != full) { pwm.Limit = full; pwm.ResetValue(); }
            Take(false);
        }

        bool Drives() { return pwm.Enabled && legs != 7 && !Tripped(); }
        void Period()
        {
            if (number == 4) { Stage(); return; }
            if (World.V61) { PeriodOne(); return; }
            Motor m = World.Motors[number - 1];
            int half = R16(0x0E) + 1;
            World.Supply();
            if (legs != 7 && World.Gate < 11) World.Error("PWM without gate supply");
            double now = World.Now, length = 2.0 * half / 132e6, start = now - length;
            int bad = Faults();
            PeriodEnd(0, bad); PeriodEnd(1, bad); PeriodEnd(2, bad);
            Look(bad);
            bool tripped = Tripped(), shorting = Shorting();
            bool external = (R16(0x04) >> 3 & 7) == 6;
            Func<double, int> mask = delegate(double t) {
                if (external && forceAt >= 0 && start + t >= forceAt) { legs = planned; forceAt = -1; }
                return shorting ? 0 : tripped ? 7 : legs;
            };
            var never = new double[] { 2, 2, 2 };
            bool apart = (R16(0x04) >> 13 & 1) != 0;
            if (m.Name == "ST" && World.EngineRpm > 0 && (legs == 7 || apart || shorting || tripped)) {
                bool dead = tripped || World.Gate < 8;
                m.Generate(length, World.VBus, t => shorting ? 7 : apart ? Separate(t, length, start, dead) : 0);
                if (!StageRuns) World.VBus = Math.Max(World.VBus - m.BusAmps * length / 470e-6, 0);
            } else m.Period(length, m.Name == "ST" ? World.VBus : World.V28, shorting ? never : up, shorting ? never : down, mask,
                ((short)R16(0x60 * 3 + 0x1A) + half) / (2.0 * half));
            if (loaded) {                                    // values of LDOK count from the next period on
                nextUp.CopyTo(up, 0); nextDown.CopyTo(down, 0);
                next4.CopyTo(own, 0);
                loaded = false;
            }
            Trigger(3);
        }
        readonly double[] busyAdc = new double[2];
        void Convert(int t)
        {
            if ((mem[0] >> t & 1) == 0) return;
            bool both = (mem[(0x10 + 0x28 * t) / 4] >> 16 & 1) != 0;                      // SYNC_MODE
            int one = t >> 2;
            t &= 3;
            for (int adc = both ? 0 : one; adc < (both ? 2 : one + 1); adc++) {
                int at = (0x10 + 0x28 * (t + 4 * adc)) / 4;
                uint n = (mem[at] >> 8 & 7) + 1;
                bool last = false;
                if (World.V61) {                             // a conversion takes 38 clocks of 33 MHz
                    if (World.Now < busyAdc[adc]) World.Error("ADC" + (adc + 1) + ": trigger " + (t + 4 * adc) + " while it works");
                    busyAdc[adc] = World.Now + n * 38 / 33e6;
                }
                for (int k = 0; k < n; k++) {
                    uint chain = mem[at + 2 + k / 2] >> 16 * (k % 2);
                    string key = (adc + 1) + "." + (chain & 15), name;
                    if (!World.Adc.TryGetValue(key, out name)) { World.Error("ADC" + key + " is not connected"); continue; }
                    uint v = (uint)Math.Max(0, Math.Min(4095, World.Voltage(name) / 3.3 * 4096));
                    mem[at + 6 + k / 2] = k % 2 == 0 ? mem[at + 6 + k / 2] & 0xFFFF0000 | v : mem[at + 6 + k / 2] & 0xFFFF | v << 16;
                    if ((chain >> 13 & 3) == 1) last = true;
                }
                if (!last) continue;
                uint flag = 1u << t + 4 * adc;
                if (World.V61) machine.ScheduleAction(TimeInterval.FromMicroseconds((ulong)(n * 1.152 + 0.5)), delegate { mem[1] |= flag; IRQ.Set(true); });
                else mem[1] |= flag;
            }
            IRQ.Set(mem[1] != 0);
        }

        // ---- for the test script
        public void Pins(string list) { foreach (string s in list.Split(',')) { var x = s.Split('='); var y = x[1].Split('.'); World.Pin[x[0]] = new[] { int.Parse(y[0]), int.Parse(y[1]) }; } }
        public void Channels(string list) { foreach (string s in list.Split(',')) { var x = s.Split('='); World.Adc[x[0]] = x[1]; } }
        public void Set(string name, double v)
        {
            switch (name) {
            case "v61": World.V61 = v > 0; break;
            case "cit_gain": World.CitGain = v; break;
            case "battery": World.Battery = v; break;
            case "rpm": World.EngineRpm = v; World.Motors[2].W = v * 2 * Math.PI / 60; break;
            case "egt": World.Egt = v; break;
            case "ohm": World.Ohm = v; break;
            case "throttle": World.Throttle = v; break;
            case "short": World.Short = v > 0; break;
            case "open_tc": Max31856.Open = v > 0; break;
            case "no_eeprom": NoEeprom = v > 0; break;
            case "alone": Alone = v > 0; break;
            case "load": World.Load = v; break;
            case "lab_volts": World.LabVolts = v; break;
            case "lab_amps": World.LabAmps = v; break;
            case "battery_lost": World.BatteryLost = v > 0; break;
            case "volts_per_krpm": World.GeneratorPerRpm = v / 1000; break;
            case "peaks": World.Motors[2].Clear(); MaxV28 = MaxVBus = MaxCoil = MinCoil = 0; break;
            case "esc_pump": World.Motors[1].Esc = v > 0; break;
            }
        }
        // The bytes of a file at a serial port as fast as 921600 baud brings them
        public void Serial(string port, string file)
        {
            byte[] d = System.IO.File.ReadAllBytes(file);
            var uart = (Antmicro.Renode.Peripherals.UART.IUART)machine[port];
            for (int i = 0; i < d.Length; i += 16) {
                int from = i;
                machine.ScheduleAction(TimeInterval.FromMicroseconds((ulong)(10.86 * i)), delegate { for (int k = from; k < Math.Min(from + 16, d.Length); k++) uart.WriteChar(d[k]); });
            }
        }
        public void Low(string pin, bool low) { if (low) World.Low.Add(pin); else World.Low.Remove(pin); }
        public string State()
        {
            World.Supply();
            var s = new StringBuilder();
            foreach (string p in World.V61 ? new[] { "GATE_10V_EN", "FUEL_VALVE", "IGNITION", "CAN_STB" } :
                new[] { "PRECHARGE", "MAIN_SW_EN", "GATE_12V_EN", "FUEL_VALVE", "IGNITION", "ESP_EN", "ESP_BOOT", "CAN_STB" })
                s.Append(p + "=" + (World.IsOutput(p) ? (World.Driven(p) ? "1" : "0") : "z") + " ");
            s.Append(string.Format(CultureInfo.InvariantCulture, "V28={0:F1} starter={1:F0} pump={2:F0} separator={3:F0} ", World.V28, World.Motors[2].Rpm, World.Motors[1].Rpm, World.Motors[0].Rpm));
            s.Append("bridges=" + (Pwm[2].Drives() ? "1" : "0") + (Pwm[1].Drives() ? "1" : "0") + (Pwm[0].Drives() ? "1" : "0") + " ");
            s.Append("short=" + (Pwm[2].Shorting() ? "1" : "0") + " converter=" + (StageRuns && Enumerable.Range(0, 4).Any(n => Pwm[3].Out(n / 2, n % 2)) ? "1" : "0") + " ");
            s.Append(string.Format(CultureInfo.InvariantCulture, "VBUS={0:F1} IBK={1:F1} MAXV28={2:F1} MAXVBUS={3:F1} MAXCOIL={4:F1} MINCOIL={5:F1} ISTARTER={6:F1} ",
                World.VBus, Coil[0] + Coil[1], MaxV28, MaxVBus, MaxCoil, MinCoil, World.Motors[2].BusAmps));
            for (int n = 2; n >= 0; n--)                     // part of the period in which the high sides are on
                s.Append((n == 2 ? "HIGH=" : "") + string.Join("/", Enumerable.Range(0, 3).Select(k => (Pwm[n].Drives() ? Pwm[n].down[k] - Pwm[n].up[k] : 0).ToString("F2", CultureInfo.InvariantCulture))) + (n > 0 ? "," : " "));
            Motor g = World.Motors[2];
            s.Append(string.Format(CultureInfo.InvariantCulture, "BACK={0:F1} LOST={1:F3} ALONE={2:F3} FET={3:F2} ", g.Backward, g.Lost, g.Alone, g.Conduct[1] / Math.Max(g.Conduct[0] + g.Conduct[1], 1e-9)));
            s.Append("edges=" + Edges + " pages=" + PageWrites + " erased=" + Erased + " programmed=" + Programmed + " lost=" + Icm.Lost + " time=" + World.Now.ToString("F3", CultureInfo.InvariantCulture));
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
