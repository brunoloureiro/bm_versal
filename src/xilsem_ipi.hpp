#pragma once

// ************************* //
//     xsem_ipi.h           //
// *********************** //

#ifdef __cplusplus
extern "C" {
#endif

#include <xstatus.h>
#include <xipipsu_hw.h>
#include <xipipsu.h>
#include "xsem_client_api.h"

#if defined(VERSAL_NET) && !defined(VERSAL_2VE_2VM)
	#define SRC_IPI_MASK	(XPAR_XIPIPS_TARGET_PSX_PMC_0_CH0_MASK)
#elif defined(VERSAL_2VE_2VM) && defined(VERSAL_NET)
	#define SRC_IPI_MASK	(XPAR_XIPIPS_TARGET_PMC_0_CH0_MASK)
#else
	#define SRC_IPI_MASK	(XPAR_XIPIPS_TARGET_PSV_PMC_0_CH0_MASK)
#endif

#ifdef SDT
    #define XSEM_SSIT_MAX_SLR_CNT	NUMBER_OF_SLRS
#endif

typedef void (*IpiCallback)(XIpiPsu *const InstancePtr);

#ifdef __cplusplus
}
#endif

// ************************* //
//     xsem_gic_setup.h     //
// *********************** //

#ifdef __cplusplus
extern "C" {
#endif

#include <xscugic.h>
#include <xscugic_hw.h>

#define INTC_DEVICE_ID	(XPAR_SCUGIC_SINGLE_DEVICE_ID)

s32 GicSetupInterruptSystem(XScuGic *gic_inst);

#define INCLUDE_XILSEM_HEADERS

#ifdef INCLUDE_XILMSEM_HEADERS

#include "xil_printf.h"
#include "sleep.h"
#include "xsem_client_api.h"

#endif

#ifdef __cplusplus
}
#endif

#include "settings.hpp"
#include "logger.hpp"

//#define XILSEM_DEBUG

#include <iostream>
#include <string>
#include <sstream>

#define CRAM_STATUS_INIT_DONE_MASK	(0X00010000U)
#define CRAM_STATUS_COR_ERR_MASK	(0X00000800U)
#define CRAM_STATUS_CRC_ERR_MASK	(0X00000400U)
#define CRAM_STATUS_UNCOR_ERR_MASK	(0X00000200U)
#define CRAM_STATUS_ECC_COR_DONE_MASK	(0X00004000U)

#define PAYLOAD_EVENT_TYPE 0
#define PAYLOAD_ERROR_EVENT_TYPE 1
#define PAYLOAD_CRAM_EVENT_TYPE 2
#define PAYLOAD_NPI_EVENT_TYPE 2

struct XilSEMErrorCount {
    int correctable_errors;
    int uncorrectable_errors;
    int crc_errors;
    int internal_errors;
};

class XilSEMIPI {
public:
    XStatus init_ipi(bool start_scan=true);
    XilSEMErrorCount get_error_count();
    XStatus start_xilsem_scan();
    XStatus stop_scan();
    void xilsem_callback(XIpiPsu *useless_pointer_for_method_signature);
    XilSEMIPI(Logger &external_logger): logger(external_logger) {}
private:
    XStatus configure_ipi();
    s32 setup_gic_interrupt();
    XStatus handle_cram_event(u32 payload[]);
    XStatus handle_npi_event(u32 payload[]);
    XIpiPsu ipi_inst;
    XScuGic gic_inst;
    XSem_Notifier Notifier = {
        .Module = XSEM_NOTIFY_CRAM,
        .Event = XSEM_EVENT_CRAM_UNCOR_ECC_ERR | XSEM_EVENT_CRAM_CRC_ERR | \
		    XSEM_EVENT_CRAM_INT_ERR | XSEM_EVENT_CRAM_COR_ECC_ERR,
	    .Flag = 1U,
    };
    Logger logger;
    int correctable_errors = 0;
    int uncorrectable_errors = 0;
    int crc_errors = 0;
    int internal_errors = 0;
};
