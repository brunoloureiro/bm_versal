#include "xilsem_ipi.hpp"

// This code is an adaptation of Xilinx's xsem_cram_example.c
// See original license below

/******************************************************************************
* Copyright (c) 2021-2022 Xilinx, Inc.  All rights reserved.
* (c) Copyright 2022-2024 Advanced Micro Devices, Inc. All Rights Reserved.
* SPDX-License-Identifier: MIT
******************************************************************************/

#ifdef __cplusplus
extern "C" {
#endif

#include "xparameters.h"
#include <unistd.h>
#ifdef SDT
#include "xinterrupt_wrap.h"
#endif

#ifdef __cplusplus
}
#endif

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
	s32 status;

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
	Xil_ExceptionEnable();

END:
	return status;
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

#ifdef SDT
	/* Setup Environment for Interrupts */
	auto this_obj_callback = [this](XIpiPsu *useless_ptr){this->xilsem_callback(useless_ptr);};
	status = XSetupInterruptSystem((void*)&ipi_inst, (void*) &this_obj_callback,
				   ipi_inst.Config.IntId,
				   ipi_inst.Config.IntrParent,
				   XINTERRUPT_DEFAULT_PRIORITY);

	/* Enable interrupt */
	XIpiPsu_InterruptEnable(&ipi_inst, XIPIPSU_ALL_MASK);
#endif

	/* Clear Any existing Interrupts */
	XIpiPsu_ClearInterruptStatus(&ipi_inst, XIPIPSU_ALL_MASK);

#ifndef SDT
	/* Connect Source IPI */
	status = XScuGic_Connect(&gic_inst, IPI_INT_ID,
			(Xil_ExceptionHandler)xilsem_callback, &ipi_inst);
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
#endif

	return status;
}

void XilSEMIPI::xilsem_callback(XIpiPsu *useless_pointer_for_method_signature){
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
            logger.info("Received CRAM Correcatble error event");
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
    
    if (XST_SUCCESS == status) {
        logger.info("Successfully enabled XilSEM interrupts.");
    }else{
        std::ostringstream error_message;
        error_message << "[" << __func__ << "] Callback Register Error: status " << status;
        logger.error(error_message.str());
        goto END;
    }

    if (start_scan){
        return start_xilsem_scan();
    }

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