/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define DTM_DMI_OP 3ULL
#define DTM_DMI_OP_OFFSET 0ULL
#define DTM_DMI_OP_LENGTH 2ULL
#define DTM_DMI_OP_BUSY 3
#define get_field(v,m) (((v)&(m))/((m)&~((m)-1)))
struct scan_field { unsigned num_bits; unsigned char *in_value; };
struct riscv_batch { bool was_run; size_t used_scans; struct scan_field *fields; };
