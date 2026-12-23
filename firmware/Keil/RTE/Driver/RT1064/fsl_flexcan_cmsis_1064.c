#include "fsl_flexcan_cmsis_1064.h"
#include "fsl_flexcan.h"
#include "fsl_clock.h"
#include "fsl_iomuxc.h"
#include "MAIN.h"
#if ( RTE_CAN_CAN1==1 )  // Only CAN1 is supported for iMX1064   

#define ARM_CAN_DRV_VERSION ARM_DRIVER_VERSION_MAJOR_MINOR(1, 3)

static const ARM_DRIVER_VERSION s_canDriverVersion = {ARM_CAN_API_VERSION, ARM_CAN_DRV_VERSION};

/* Driver capabilities for CAN */
static const ARM_CAN_CAPABILITIES s_canDriverCapabilities = {
    1, /* Supports Transmission */
    1, /* Supports Reception */
    1  /* Supports Error Handling */
};

// CAN Driver State
static uint8_t can_flags = CAN_FLAG_UNINIT;

// FlexCAN Handle
flexcan_handle_t flexcanHandle;
volatile bool txComplete = false;
volatile bool rxComplete = false;

// CAN Callback function for handling events like transmission and reception
static void CAN_Callback(CAN_Type *base, flexcan_handle_t *handle, status_t status, uint32_t result)
{
    switch (status)
    {
        case kStatus_FLEXCAN_RxIdle:
            if (result == CAN_MESSAGE_BUFFER_NUM)
            {
                rxComplete = true;  // Flag when message received
            }
            break;
        case kStatus_FLEXCAN_TxIdle:
            if (result == CAN_MESSAGE_BUFFER_NUM)
            {
                txComplete = true;  // Flag when message transmitted
            }
            break;
        default:
            break;
    }
}

// Driver initialization for CAN1
static int32_t CAN_Initialize(ARM_CAN_SignalUnitEvent_t cb_unit_event, ARM_CAN_SignalObjectEvent_t cb_object_event, cmsis_can_driver_state_t *can)
{
    if (can->flags != CAN_FLAG_UNINIT)
    {
        return ARM_DRIVER_ERROR;  // Already initialized
    }

    // Initialize FlexCAN configuration
    flexcan_config_t flexcanConfig;
    FLEXCAN_GetDefaultConfig(&flexcanConfig);

    // Set CAN bitrate and clock frequency
    flexcanConfig.bitRate = 500000U;  // 500 kbps default bitrate
    FLEXCAN_Init(can->resource->base, &flexcanConfig, can->resource->GetFreq());

    // Create FlexCAN handle and set the callback function
    FLEXCAN_TransferCreateHandle(can->resource->base, &flexcanHandle, CAN_Callback, NULL);

    can->flags |= CAN_FLAG_INIT;  // Mark as initialized
    return ARM_DRIVER_OK;
}

// Driver uninitialization for CAN1
static int32_t CAN_Uninitialize(cmsis_can_driver_state_t *can)
{
    if (can->flags == CAN_FLAG_UNINIT)
    {
        return ARM_DRIVER_ERROR;  // Already uninitialized
    }

    // Deinitialize CAN peripheral
    FLEXCAN_Deinit(can->resource->base);
    can->flags = CAN_FLAG_UNINIT;  // Mark as uninitialized
    return ARM_DRIVER_OK;
}

// CAN message transmission
static int32_t CAN_Transmit(const ARM_CAN_MSG_INFO *msg_info, cmsis_can_driver_state_t *can)
{
    if (can->flags == CAN_FLAG_UNINIT)
    {
        return ARM_DRIVER_ERROR;  // Driver not initialized
    }

    // Prepare CAN message frame for transmission
    flexcan_frame_t frame;
    frame.id = msg_info->id;
    frame.format = kFLEXCAN_FrameFormatStandard;  // Standard ID format
    frame.type = kFLEXCAN_FrameTypeData;         // Data frame
    frame.length = msg_info->dlc;                // DLC length
    memcpy(frame.data, msg_info->data, msg_info->dlc);  // Copy data to frame

    flexcan_mb_transfer_t txXfer;
    txXfer.mbIdx = CAN_MESSAGE_BUFFER_NUM;  // Set message buffer index for TX
    txXfer.frame = &frame;

    // Send CAN message (non-blocking)
    FLEXCAN_TransferSendNonBlocking(can->resource->base, &flexcanHandle, &txXfer);

    // Wait until TX is complete
    while (!txComplete)
    {
    }

    txComplete = false;  // Reset flag
    return ARM_DRIVER_OK;
}

// CAN message reception
static int32_t CAN_Receive(ARM_CAN_MSG_INFO *msg_info, cmsis_can_driver_state_t *can)
{
    if (can->flags == CAN_FLAG_UNINIT)
    {
        return ARM_DRIVER_ERROR;  // Driver not initialized
    }

    // Prepare CAN frame for reception
    flexcan_frame_t frame;
    flexcan_mb_transfer_t rxXfer;
    rxXfer.mbIdx = CAN_MESSAGE_BUFFER_NUM;  // Set message buffer index for RX
    rxXfer.frame = &frame;

    // Receive CAN message (non-blocking)
    FLEXCAN_TransferReceiveNonBlocking(can->resource->base, &flexcanHandle, &rxXfer);

    // Wait until RX is complete
    while (!rxComplete)
    {
    }

    rxComplete = false;  // Reset flag

    // Copy received data to msg_info structure
    msg_info->id = frame.id;
    msg_info->dlc = frame.length;
    memcpy(msg_info->data, frame.data, frame.length);

    return ARM_DRIVER_OK;
}

// CAN control (e.g., setting bitrate)
static int32_t CAN_Control(uint32_t control, uint32_t arg, cmsis_can_driver_state_t *can)
{
    if (can->flags == CAN_FLAG_UNINIT)
    {
        return ARM_DRIVER_ERROR;  // Driver not initialized
    }

    switch (control)
    {
        case ARM_CAN_SET_BITRATE:
            // Set bitrate for CAN
            FLEXCAN_SetBaudRate(can->resource->base, arg);
            return ARM_DRIVER_OK;

        default:
            return ARM_DRIVER_ERROR_UNSUPPORTED;  // Unsupported control command
    }
}

// CAN power control (e.g., powering off)
static int32_t CAN_PowerControl(ARM_POWER_STATE state, cmsis_can_driver_state_t *can)
{
    int32_t result = ARM_DRIVER_OK;

    // Ensure the CAN peripheral is properly initialized and powered on or off based on the state
    switch (state)
    {
        case ARM_POWER_OFF:
            if ((can->flags & (uint8_t)CAN_FLAG_POWER) != 0U)
            {
                /* Terminate any pending data transfers if necessary */
                (void)CAN_Uninitialize(can);

                /* Disable the CAN peripheral */
                FLEXCAN_Deinit(can->resource->base);
                can->flags = CAN_FLAG_UNINIT;  // Mark the driver as uninitialized
            }
            break;

        case ARM_POWER_LOW:
            result = ARM_DRIVER_ERROR_UNSUPPORTED;
            break;

        case ARM_POWER_FULL:
            if (can->flags == CAN_FLAG_UNINIT)
            {
                result = ARM_DRIVER_ERROR;
                break;
            }

            if ((can->flags & (uint8_t)CAN_FLAG_POWER) != 0U)
            {
                /* Driver already powered */
                break;
            }

            /* Initialize CAN peripheral with default configuration */
            flexcan_config_t flexcanConfig;
            FLEXCAN_GetDefaultConfig(&flexcanConfig);

            /* Set the CAN bitrate (this can be adjusted as needed) */
            flexcanConfig.bitRate = 500000U;  // 500 kbps default bitrate
            FLEXCAN_Init(can->resource->base, &flexcanConfig, can->resource->GetFreq());

            /* Set up interrupts if necessary (using callback) */
            FLEXCAN_TransferCreateHandle(can->resource->base, &flexcanHandle, CAN_Callback, NULL);

            /* Mark the driver as powered */
            can->flags |= (uint8_t)CAN_FLAG_POWER;

            break;

        default:
            result = ARM_DRIVER_ERROR_UNSUPPORTED;
            break;
    }

    return result;
}

// Get CAN status (e.g., check if the bus is busy)
static ARM_CAN_STATUS CAN_GetStatus(cmsis_can_driver_state_t *can)
{
    ARM_CAN_STATUS status = {0};
    uint32_t can_status = FLEXCAN_GetStatusFlags(can->resource->base);

    status.busy = (can_status & kFLEXCAN_BusyFlag) ? 1 : 0;  // Set busy flag
    return status;
}

// Driver instance for CAN1
ARM_DRIVER_CAN Driver_CAN = {
    CAN_GetVersion,
    CAN_GetCapabilities,
    CAN_Initialize,
    CAN_Uninitialize,
    CAN_Transmit,
    CAN_Receive,
    CAN_Control,
    CAN_PowerControl,
    CAN_GetStatus
};

#endif
