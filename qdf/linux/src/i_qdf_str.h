/*
 * Copyright (c) 2018-2020 The Linux Foundation. All rights reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for
 * any purpose with or without fee is hereby granted, provided that the
 * above copyright notice and this permission notice appear in all
 * copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL
 * WARRANTIES WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE
 * AUTHOR BE LIABLE FOR ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL
 * DAMAGES OR ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR
 * PROFITS, WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER
 * TORTIOUS ACTION, ARISING OUT OF OR IN CONNECTION WITH THE USE OR
 * PERFORMANCE OF THIS SOFTWARE.
 */

/**
 * DOC: i_qdf_str.h
 * Linux-specific implementations for qdf_str
 */

#ifndef __I_QDF_STR_H
#define __I_QDF_STR_H

#include <linux/version.h>
#include "linux/string.h"

/*
 * strlcpy() was removed in Linux 6.18. qdf_str_lcopy() retains its
 * strlcpy-compatible source-length return contract on both old and new
 * kernels.
 */
static inline size_t qdf_linux_strlcpy(char *dest, const char *src,
				       size_t dest_size)
{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 18, 0)
	ssize_t copied = strscpy(dest, src, dest_size);

	return copied < 0 ? strlen(src) : copied;
#else
	return strlcpy(dest, src, dest_size);
#endif
}

#define __qdf_is_space(c) isspace(c)
#define __qdf_str_cmp(left, right) strcmp(left, right)
#define __qdf_str_lcopy(dest, src, dest_size) \
	qdf_linux_strlcpy(dest, src, dest_size)
#define __qdf_str_left_trim(str) skip_spaces(str)
#define __qdf_str_len(str) strlen(str)
#define __qdf_str_trim(str) strim(str)
#define __qdf_str_nlen(str, limit) strnlen(str, limit)
#define __qdf_str_ncmp(left, right, limit) strncmp(left, right, limit)
#define __qdf_str_sep(buf, delim) strsep(buf, delim)

#endif /* __I_QDF_STR_H */
