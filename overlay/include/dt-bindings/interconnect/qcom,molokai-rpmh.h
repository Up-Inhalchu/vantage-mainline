/* SPDX-License-Identifier: (GPL-2.0-only OR BSD-2-Clause) */
/*
 * Molokai interconnect IDs
 *
 * Molokai keeps the Kaanapali node IDs for every node the two SoCs share,
 * so this only adds the nodes Kaanapali does not have. On Molokai the
 * aggre1-noc and aggre2-noc providers use the Kaanapali aggre-noc IDs,
 * and cnoc-main also carries SLAVE_PCIE_CFG.
 */

#ifndef __DT_BINDINGS_INTERCONNECT_QCOM_MOLOKAI_H
#define __DT_BINDINGS_INTERCONNECT_QCOM_MOLOKAI_H

#include <dt-bindings/interconnect/qcom,kaanapali-rpmh.h>

/* cnoc-cfg */
#define SLAVE_CNOC_MNOC_HF_CFG			36
#define SLAVE_CNOC_MNOC_SF_CFG			37

/* mmss-noc */
#define MASTER_CNOC_MNOC_HF_CFG			15
#define MASTER_CNOC_MNOC_SF_CFG			16
#define SLAVE_SERVICE_MNOC_HF			17
#define SLAVE_SERVICE_MNOC_SF			18

#endif
