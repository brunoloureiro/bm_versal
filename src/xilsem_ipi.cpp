#include "xilsem_ipi.hpp"

// This code is an adaptation of Xilinx's xsem_cram_example.c
// See original license below

/******************************************************************************
* Copyright (c) 2021-2022 Xilinx, Inc.  All rights reserved.
* (c) Copyright 2022-2024 Advanced Micro Devices, Inc. All Rights Reserved.
* SPDX-License-Identifier: MIT
******************************************************************************/

extern "C" {
    #include "xparameters.h"
    #include <unistd.h>
    #ifdef SDT
        #include "xinterrupt_wrap.h"
    #endif
}

#ifndef SDT
	#define IPI_INT_ID		(XPAR_XIPIPSU_0_INT_ID)
	#define IPI_TEST_CHANNEL_ID	(XPAR_XIPIPSU_0_DEVICE_ID)
#else
	#define IPI_INT_ID		(XPAR_XIPIPSU_0_INTERRUPTS)
	#define IPI_TEST_CHANNEL_ID	(XPAR_XIPIPSU_0_BASEADDR)
#endif

#include <iostream>
#include <string>
#include <sstream>



s32 XilSEMIPI::setup_gic_interrupt()
{
	s32 status = XST_FAILURE;

	XScuGic_Config *gic_cfg_ptr = XScuGic_LookupConfig(INTC_DEVICE_ID);
	if (NULL == gic_cfg_ptr) {
		logger.error("XScuGic_LookupConfig() failed");
		goto END;
	}

	status = XScuGic_CfgInitialize(&gic_inst, gic_cfg_ptr, \
			gic_cfg_ptr->CpuBaseAddress);
	if (XST_SUCCESS != status) {
        std::ostringstream error_message;
        error_message << "XScuGic_CfgInitialize() failed with error: " << status;
        logger.error(error_message.str());
		goto END;
	}

	/*
	 * Connect the interrupt controller interrupt Handler to the
	 * hardware interrupt handling logic in the processor.
	 */
#if defined (__aarch64__)
	Xil_ExceptionRegisterHandler(XIL_EXCEPTION_ID_FIQ_INT,
#elif defined (__arm__)
	Xil_ExceptionRegisterHandler(XIL_EXCEPTION_ID_IRQ_INT,
#endif
		(Xil_ExceptionHandler)XScuGic_InterruptHandler, &gic_inst);
    // unsure if init is necessary
    Xil_ExceptionInit();
	Xil_ExceptionEnable();
    

END:
	return status;
}

#define XILSEM_USE_GLOBAL_VAR

#ifdef XILSEM_USE_GLOBAL_VAR
void* _REGISTERED_IPI_INSTANCE = NULL;
#endif

static void ipi_irq_handler(XIpiPsu* callback_ref)
{
    //xil_printf("Got an interrupt\n");
#ifdef XILSEM_USE_GLOBAL_VAR
    if (_REGISTERED_IPI_INSTANCE == NULL){
        xil_printf("IPI Instance is not registered (nullptr), aborting\n");
        exit(-5);
    }
    auto *self = static_cast<XilSEMIPI *>(_REGISTERED_IPI_INSTANCE);
#else
    auto *self = static_cast<XilSEMIPI *>(callback_ref);
#endif
    self->xilsem_callback();
}

XStatus XilSEMIPI::configure_ipi()
{
    int status = XST_FAILURE;
	XIpiPsu_Config *ipi_config_ptr;

	if (&ipi_inst == NULL) {
        std::ostringstream error_message;
		error_message << __func__ << " ERROR IPI Instance is NULL";
        logger.error(error_message.str());
		return status;
	}

	if (&gic_inst == NULL) {
        std::ostringstream error_message;
		error_message << __func__ << " ERROR GIC Instance is NULL";
		logger.error(error_message.str());
        return status;
	}

	/* Look Up the config data */
	ipi_config_ptr = XIpiPsu_LookupConfig(IPI_TEST_CHANNEL_ID);
	if (ipi_config_ptr == NULL) {
		status = XST_FAILURE;
        std::ostringstream error_message;
		error_message << __func__ << " ERROR in getting CfgPtr";
        logger.error(error_message.str());
        return status;
	}

	/* Init with the Cfg Data */
    // XIpiPsu_CfgInitialize is a XilSEM lib function
	status = XIpiPsu_CfgInitialize(&ipi_inst, ipi_config_ptr, \
			ipi_config_ptr->BaseAddress);
	if (status != XST_SUCCESS) {
        std::ostringstream error_message;
		error_message << __func__ << " ERROR in configuring IPI: " << status;
        logger.error(error_message.str());
		return status;
	}

	//auto this_obj_callback = [this](XIpiPsu *useless_ptr){this->xilsem_callback(useless_ptr);};

// TODO:
// look a bit more into this
// it is still not working (I think, but double check by running with some prints)
//  the logic seems sound, so maybe it is some pointer being passed wrong?
//    like, passing the pointer of a pointer by accident?
// worst-case scenario, I can declare a global variable (puke)
// and call it from the static method
//   the init() would register >> this << as the instance to call
//   definitely a gross implementation, but should work

#ifdef SDT
	/* Setup Environment for Interrupts */
#ifdef XILSEM_USE_GLOBAL_VAR
    status = XSetupInterruptSystem((void*)&ipi_inst, (void*) &ipi_irq_handler,
#else
	status = XSetupInterruptSystem((void*)this, (void*) &ipi_irq_handler,
#endif
				   ipi_inst.Config.IntId,
				   ipi_inst.Config.IntrParent,
				   XINTERRUPT_DEFAULT_PRIORITY);
    if (status == XST_SUCCESS){
        logger.debug("Successfully setup interrupt system.");
        std::ostringstream info_message;
        info_message << "IPI IntId = " << ipi_inst.Config.IntId;
        logger.debug(info_message.str());
    }else{
        std::ostringstream error_message;
        error_message << "[" << __func__ << "] Error setting up interrupt system - return: " << status;
        logger.error(error_message.str());
		return status;
    }
	/* Enable interrupt */
    XIpiPsu_ClearInterruptStatus(&ipi_inst, XIPIPSU_ALL_MASK);
	XIpiPsu_InterruptEnable(&ipi_inst, XIPIPSU_ALL_MASK);
#endif

	/* Clear Any existing Interrupts */
	XIpiPsu_ClearInterruptStatus(&ipi_inst, XIPIPSU_ALL_MASK);

#ifndef SDT
	/* Connect Source IPI */
	status = XScuGic_Connect(&gic_inst, IPI_INT_ID,
#ifdef XILSEM_USE_GLOBAL_VAR
            (Xil_ExceptionHandler) ipi_irq_handler, &ipi_inst);
#else
			(Xil_ExceptionHandler) ipi_irq_handler, this);
#endif
	if (status == XST_SUCCESS) {
        logger.debug("Successfully connected source IPI");
    }else{
        std::ostringstream error_message;
        error_message << __func__ << " ERROR in GIC connect: " << status;
        logger.error(error_message.str());
		return status;
	}
	/* Enable IPI interrupt at GIC */
	XScuGic_Enable(&gic_inst, IPI_INT_ID);
    XIpiPsu_InterruptEnable(&ipi_inst, XIPIPSU_ALL_MASK);
#endif

	return status;
}

void XilSEMIPI::xilsem_callback(){
    logger.debug("Callback called - starting");
    XStatus status;
	u32 payload[PAYLOAD_ARG_CNT] = {0};
    // TODO: replace SRC_IPI_MASK with object attribute
    status = XIpiPsu_ReadMessage(&ipi_inst, SRC_IPI_MASK, payload, \
			PAYLOAD_ARG_CNT, XIPIPSU_BUF_TYPE_MSG);
	if (status == XST_SUCCESS) {
        logger.debug("Successfully read IPI PSU message.");
    }else{
		std::ostringstream error_message;
        error_message << "Error while reading IPI buffer: " << status;
        logger.error(error_message.str());
        return;
	}

    if (payload[PAYLOAD_EVENT_TYPE] == XSEM_EVENT_ERROR){
        switch(payload[PAYLOAD_ERROR_EVENT_TYPE]){
            case XSEM_NOTIFY_CRAM:
                handle_cram_event(payload);
                break;
            case XSEM_NOTIFY_NPI:
                handle_npi_event(payload);
                break;
            default:
                // TODO: replace [0] [1] etc with the consts defined
                std::ostringstream error_message;
                error_message << "[" << __func__ << "] " << "Error while parsing callback - "
                    << "unexpected error type received: " << payload[0] << " --- "
                    << payload[1] << " --- " << payload[2];
                logger.error(error_message.str());
        }
    }else{
        // TODO: replace [0] [1] etc with the consts defined
        std::ostringstream error_message;
        error_message << "[" << __func__ << "] " << "Error while parsing callback - "
            << "unexpected interrupt type received: " << payload[0] << " --- "
                    << payload[1] << " --- " << payload[2];
        logger.error(error_message.str());
    }
    // TODO: replace SRC_IPI_MASK with object attribute
    XIpiPsu_ClearInterruptStatus(&ipi_inst, SRC_IPI_MASK);
}

XStatus XilSEMIPI::handle_cram_event(u32 payload[]){
    switch(payload[PAYLOAD_CRAM_EVENT_TYPE]){
        // TODO:
        // uncorrectable errors mess up the scan.
        // to keep going, we would need to clear something, and re-start the scan
        // unsure if this makes sense, though. might be best to leave it off anyway?
        case XSEM_EVENT_CRAM_UNCOR_ECC_ERR:
            logger.error("Received CRAM Uncorrectable error event");
            uncorrectable_errors++;
            break;
        case XSEM_EVENT_CRAM_CRC_ERR:
            logger.error("Received CRAM CRC error event");
            crc_errors++;
            break;
        case XSEM_EVENT_CRAM_INT_ERR:
            logger.error("[ALERT] Received internal error event" \
                " notification from XilSEM");
            internal_errors++;
            break;
        case XSEM_EVENT_CRAM_COR_ECC_ERR:
            logger.info("Received CRAM Correctable error event");
            correctable_errors++;
            break;
        default:
            // TODO: replace [0] [1] etc with the consts defined
            std::ostringstream error_message;
            error_message << "[" << __func__ << "] " << "Error while parsing XilSEM CRAM event - "
                << "unexpected value received: " << payload[0] << " --- "
                << payload[1] << " --- " << payload[2];
            logger.error(error_message.str());
            return XST_FAILURE;
    }
    return XST_SUCCESS;
}

// TODO: FINISH THIS
#define SOME_NPI_ERROR 1
XStatus XilSEMIPI::handle_npi_event(u32 payload[]){
    switch(payload[PAYLOAD_NPI_EVENT_TYPE]){
        case SOME_NPI_ERROR:
            // log something
            // maybe increment a counter
            break;
        // some other case...
        default:
            // TODO: replace [0] [1] etc with the consts defined
            std::ostringstream error_message;
            error_message << "[" << __func__ << "] " << "Error while parsing XilSEM NPI event - "
                << "unexpected value received: " << payload[0] << " --- "
                << payload[1] << " --- " << payload[2];
            logger.error(error_message.str());
            return XST_FAILURE;
    }
    return XST_SUCCESS;
}

XStatus XilSEMIPI::init_ipi(bool start_scan){
#ifdef XILSEM_USE_GLOBAL_VAR
    _REGISTERED_IPI_INSTANCE = (void*) this;
    logger.debug("Registered self as global IPI instance (v6 - references to objects as attributes)");
#endif
    XStatus status = XST_FAILURE;

    /* GIC Initialize */
    status = setup_gic_interrupt();
    if (status == XST_SUCCESS) {
        logger.debug("Successfully configured GIC.");
    }else{
        std::ostringstream error_message;
        error_message << "GicSetupInterruptSystem failed with error: " << status;
        logger.error(error_message.str());
        goto END;
    }

    status = configure_ipi();
    if (status == XST_SUCCESS) {
        logger.debug("Successfully configured IPI.");
    }else{
        std::ostringstream error_message;
        error_message << "[" << __func__ << "] IPI Config Error: status " << status;
        logger.error(error_message.str());
        goto END;
    }

    // TODO: MAKE SURE THAT THIS RETURNS XStatus
    //   update: it does not.
    // TODO: replace SRC_IPI_MASK with object attribute
    
    XIpiPsu_InterruptEnable(&ipi_inst, SRC_IPI_MASK);

    status = XSem_RegisterEvent(&ipi_inst, &notifier);
    
    if (XST_SUCCESS == status) {
        logger.info("Successfully enabled XilSEM notifications.");
    }else{
        std::ostringstream error_message;
        error_message << "[" << __func__ << "] Notifier Register Error: status " << status;
        logger.error(error_message.str());
        goto END;
    }

    if (start_scan){
        /* Check if it is already initialized on start-up
        */
        XSemCfrStatus cfr_status_info = {0};
        (void)XSem_CmdCfrGetStatus(&cfr_status_info);

        u32 is_init_done = cfr_status_info.Status & CRAM_STATUS_INIT_DONE_MASK;
        if (is_init_done != CRAM_STATUS_INIT_DONE_MASK) {
            logger.debug("CRAM scan was not set to immediately start. Starting now.");
            status = start_xilsem_scan();
        } else {
            logger.debug("CRAM scan is configured for immediate start");
            status = XST_SUCCESS;
        }
    }
    logger.debug("Triggering a debug interrupt");
    XIpiPsu_TriggerIpi(&ipi_inst, SRC_IPI_MASK);

    END:
        return status;
}


// TODO: finish this
XilSEMErrorCount XilSEMIPI::get_error_count(){
    XilSEMErrorCount error_count;

    error_count.correctable_errors = correctable_errors;
    error_count.uncorrectable_errors = uncorrectable_errors;
    error_count.crc_errors = crc_errors;
    error_count.internal_errors = internal_errors;

    return error_count;
}

XStatus XilSEMIPI::start_xilsem_scan(){
    XStatus status = XST_FAILURE;
    // TODO: update variable name (ipi_resp)
    XSemIpiResp IpiResp={0};

    status = XSem_CmdCfrStartScan(&ipi_inst, &IpiResp);
    if ((XST_SUCCESS == status) && \
            (CMD_ACK_CFR_START_SCAN == IpiResp.RespMsg1) && \
            (XST_SUCCESS == IpiResp.RespMsg2)) {
        std::ostringstream info_message;
        info_message << "[" << __func__ << "] Started CRAM scan successfully.";
        logger.info(info_message.str());
    } else {
        std::ostringstream error_message;
        error_message << "[" << __func__ << "] "
                      << "Error when starting CRAM scan. status 0x" << std::hex << status
                      << " Ack 0x" << IpiResp.RespMsg1 
                      << " Ret 0x" << IpiResp.RespMsg2;
        logger.error(error_message.str());
        status = XST_FAILURE;
    }

    return status;
}

XStatus XilSEMIPI::stop_scan(){
    XStatus status = XST_FAILURE;
    // TODO: update variable name (ipi_resp)
    XSemIpiResp IpiResp={0};

    status = XSem_CmdCfrStopScan(&ipi_inst, &IpiResp);
    if ((XST_SUCCESS == status) && \
            (CMD_ACK_CFR_STOP_SCAN == IpiResp.RespMsg1) && \
            (XST_SUCCESS == IpiResp.RespMsg2)) {
        std::ostringstream info_message;
        info_message << "[" << __func__ << "] Stopped CRAM scan successfully.";
        logger.info(info_message.str());
    } else {
        std::ostringstream error_message;
        error_message << "[" << __func__ << "] "
                      << "Error when stopping CRAM scan. status 0x" << std::hex << status
                      << " Ack 0x" << IpiResp.RespMsg1 
                      << " Ret 0x" << IpiResp.RespMsg2;
        logger.error(error_message.str());
        status = XST_FAILURE;
    }

    return status;
}

#ifdef ENABLE_XILSEM_INJECTIONS

/*
    INJECTION CODE ADAPTED FROM XILINX'S XILSEM_CRAM_EXAMPLE.
    ORIGINAL LICENSE BELOW:
*/

/******************************************************************************
* Copyright (c) 2021-2022 Xilinx, Inc.  All rights reserved.
* (c) Copyright 2022-2024 Advanced Micro Devices, Inc. All Rights Reserved.
* SPDX-License-Identifier: MIT
******************************************************************************/
/**
 * @file xsem_cram_example.c
 *
 * This file has XilSEM CRAM error injection example
 *
 * <pre>
 * MODIFICATION HISTORY:
 *
 * Ver   Who   Date        Changes
 * ----  ----  ----------  ---------------------------------------------------
 * 0.1   gm    03/16/2021  Initial Creation
 * 0.2	 hv    07/19/2021  Updated to give more information without debug
 *                         prints in XilSEM server
 * 0.3   rama  09/20/2021  Added more description on error injection
 *                         arguments for different types of errors and XilSEM
 *                         behavior after each type of the error
 * 0.4	 hv    01/11/2022  Added steps to read frame ECC over IPI
 * 0.5   rama  01/14/2022  Added example for reading Total frames & golden CRC
 * 0.6	 hv    01/17/2022  Added example for reading CRAM and NPI
 *                         configuration over IPI
 * 0.7   hb    02/10/2022  Modified print information
 * 0.8   gayu  05/19/2023  Added Test print summary and updated copyright
 *                         information
 * 0.9   anv   10/18/2023  Added macro protection to Enable Error Injection
 *                         Feature usage and Updated to get
 *                         XilSEM CRAM status prints
 * 1.0   gayu  01/18/2024  Moved Error injection sequence in the end of
 *                         main function to get clear prints.
 * 1.1   anv   07/24/2024  Fixed incorrect prints for last seven CE location
 *                         details & Added Macro protection to invoke
 *                         CORR/CRC/UNCORR Err injection functions.
 * </pre>
 *
 *****************************************************************************/

XStatus XilSEMIPI::inject_error(
    XSemCfrErrInjData error_data,
    bool stop_scanning,
    bool start_scanning
){
    if (stop_scanning){
        XStatus stop_status = stop_scan();
        if (stop_status != XST_SUCCESS){
            std::ostringstream error_message;
            error_message << "[" << __func__ << "] "
                        << "Could not perform injection - error stopping the scan: " << stop_status;
            logger.error(error_message.str());
            return stop_status;
        }
    }
    XStatus status = XST_FAILURE;
	XSemIpiResp ipi_response = {0};

	status = XSem_CmdCfrNjctErr(&ipi_inst, &error_data, &ipi_response);

	if ((status == XST_SUCCESS) && \
			(ipi_response.RespMsg1 == CMD_ACK_CFR_NJCT_ERR)) {
		if (ipi_response.RespMsg2 == XST_SUCCESS){
            std::ostringstream info_message;
            info_message << "[" << __func__ << "] "
                        << "XilSEM error injected successfully.";
            logger.debug(info_message.str());

            if (start_scanning){
                XStatus start_status = start_xilsem_scan();
                if (start_status != XST_SUCCESS){
                    std::ostringstream error_message;
                    error_message << "[" << __func__ << "] "
                                << "Could not complete injection successfully - error restarting the scan: " << start_status;
                    logger.error(error_message.str());
                    return start_status;
                }
            }
        }else{
            std::ostringstream error_message;
            error_message <<  "[" << __func__ << "] "
                        << "Error during XilSEM injection. "
                        << "Return was not successful: 0x" << std::hex << ipi_response.RespMsg2;
			logger.error(error_message.str());
			status = (XStatus) ipi_response.RespMsg2;
		}
	}else {
        std::ostringstream error_message;
        error_message <<  "[" << __func__ << "] "
            << "Error during XilSEM injection. "
            << "Status 0x" << std::hex << status
            << " Ack 0x" << std::hex << ipi_response.RespMsg1
            << " Return 0x" << std::hex << ipi_response.RespMsg2;
		logger.error(error_message.str());
	}

	return status;
}

/******************************************************************************
 * @brief	This function is used to inject 1-bit correctable error
 *
 * @return	Status : Success or Failure
 *****************************************************************************/
XStatus XilSEMIPI::inject_correctable_error()
{
	/* To inject correctable error, inject error in single bit position in
	 * any of the row/frame/qword. The argument details are
	 * ErrData[0]: Frame Address : 0, Quadword: 3, Bit position: 4, Row: 0
	 * Valid ranges: Row 0-3, Qword 0-24, Bit position 0-127,
	 * For frame address, refer to the LAST_FRAME_TOP (CFRAME_REG) and
	 * LAST_FRAME_BOT (CFRAME_REG) registers.
	 * In Qword 12, 0-23 & 48-71 are syndrome bits. All other bits are data bits.
	 * To inject single bit error in syndrome, select Qword 12 in any of the
	 * frame with bit position in range of 0-23 or 48-71
	 */
	XSemCfrErrInjData error_data = {0, 3, 4, 0};
	XStatus status = 0U;

    std::ostringstream debug_message;
    debug_message << "Attempting to inject correctable error:"
        << " frame:" << error_data.Efar
        << " qword:" << error_data.Qword
        << " bit:" << error_data.Bit
        << " row:" << error_data.Row;
    logger.debug(debug_message.str());

    bool stop_scanning = true;
    bool start_scanning = true;

	status = inject_error(error_data, stop_scanning, start_scanning);
	if(status == XST_SUCCESS){
        std::ostringstream debug_message;
        debug_message << "Correctable error injected successfully:"
            << " frame:" << error_data.Efar
            << " qword:" << error_data.Qword
            << " bit:" << error_data.Bit
            << " row:" << error_data.Row;
        logger.debug(debug_message.str());
    }else{
		std::ostringstream error_message;
        error_message << "Could not inject correctable error - return " << status
            << " frame:" << error_data.Efar
            << " qword:" << error_data.Qword
            << " bit:" << error_data.Bit
            << " row:" << error_data.Row;
        logger.error(error_message.str());
	}

	return status;
}

/******************************************************************************
 * @brief	This function is used to inject Uncorrectable error
 *
 * @return	Status : Success or Failure
 *****************************************************************************/
XStatus XilSEMIPI::inject_uncorrectable_error()
{
	/* To inject uncorrectable error, the injection has to be done in alternate
	 * bit positions in the same qword. The argument details are
	 * ErrData[0]: Frame Address : 0, Quadword: 0, Bit position: 2, Row: 0
	 * ErrData[1]: Frame Address : 0, Quadword: 0, Bit position: 4, Row: 0
	 */
    int const inj_error_count = 2;
	XSemCfrErrInjData error_data[inj_error_count] = {
        {0, 0, 2, 0},
		{0, 0, 4, 0},
	};
	XStatus status = XST_FAILURE;
	
    for (int i = 0; i < inj_error_count; ++i){
        std::ostringstream debug_message;
        // TODO: refactor a bit to avoid so much repetition
        debug_message << "Attempting to inject uncorrectable error:"
            << " error_num:" << i << " total_err:" << inj_error_count
            << " frame:" << error_data[i].Efar
            << " qword:" << error_data[i].Qword
            << " bit:" << error_data[i].Bit
            << " row:" << error_data[i].Row;
        logger.debug(debug_message.str());

        bool stop_scanning = i == 0; // stop on first error
        bool start_scanning = i+1 == inj_error_count; // start on last

        status = inject_error(error_data[i], stop_scanning, start_scanning);
        if(status == XST_SUCCESS){
            std::ostringstream debug_message;
            debug_message << "Uncorrectable error injected successfully:"
                << " error_num:" << i << " total_err:" << inj_error_count
                << " frame:" << error_data[i].Efar
                << " qword:" << error_data[i].Qword
                << " bit:" << error_data[i].Bit
                << " row:" << error_data[i].Row;
            logger.debug(debug_message.str());
        }else{
            std::ostringstream error_message;
            error_message << "Could not inject uncorrectable error - return " << status
                << " error_num:" << i << " total_err:" << inj_error_count
                << " frame:" << error_data[i].Efar
                << " qword:" << error_data[i].Qword
                << " bit:" << error_data[i].Bit
                << " row:" << error_data[i].Row;
            logger.error(error_message.str());
            break;
        }
    }

	return status;
}

/******************************************************************************
 * @brief	This function is used to inject CRC error. This error is treated as
 * uncorrectable error.
 *
 * @return	Status : Success or Failure
 *****************************************************************************/
XStatus XilSEMIPI::inject_crc_error()
{
	/* To inject CRC error, the injection has to be done in alternate bit
     * positions of the same qword in 3 or more than 3 positions.
	 * The argument details are
	 * ErrData[0]: Frame Address : 0, Quadword: 0, Bit position: 0, Row: 0
	 * ErrData[1]: Frame Address : 0, Quadword: 0, Bit position: 2, Row: 0
	 * ErrData[2]: Frame Address : 0, Quadword: 0, Bit position: 4, Row: 0
	 * ErrData[3]: Frame Address : 0, Quadword: 0, Bit position: 6, Row: 0
	 */
    int const inj_error_count = 4;
	XSemCfrErrInjData error_data[inj_error_count] = {
        {0, 0, 0, 0},
        {0, 0, 2, 0},
        {0, 0, 4, 0},
        {0, 0, 6, 0},
    };
	XStatus status = XST_FAILURE;
	
    for (int i = 0; i < inj_error_count; ++i){
        std::ostringstream debug_message;
        debug_message << "Attempting to inject CRC error:"
            << " error_num:" << i << " total_err:" << inj_error_count
            << " frame:" << error_data[i].Efar
            << " qword:" << error_data[i].Qword
            << " bit:" << error_data[i].Bit
            << " row:" << error_data[i].Row;
        logger.debug(debug_message.str());

        bool stop_scanning = i == 0; // stop on first error
        bool start_scanning = i+1 == inj_error_count; // start on last

        status = inject_error(error_data[i], stop_scanning, start_scanning);
        if(status == XST_SUCCESS){
            std::ostringstream debug_message;
            debug_message << "CEC error injected successfully:"
                << " error_num:" << i << " total_err:" << inj_error_count
                << " frame:" << error_data[i].Efar
                << " qword:" << error_data[i].Qword
                << " bit:" << error_data[i].Bit
                << " row:" << error_data[i].Row;
            logger.debug(debug_message.str());
        }else{
            std::ostringstream error_message;
            error_message << "Could not inject CRC error - return " << status
                << " error_num:" << i << " total_err:" << inj_error_count
                << " frame:" << error_data[i].Efar
                << " qword:" << error_data[i].Qword
                << " bit:" << error_data[i].Bit
                << " row:" << error_data[i].Row;
            logger.error(error_message.str());
            break;
        }
    }

	return status;
}
#endif // END ENABLE_XILSEM_INJECTIONS