/***************************************************************************
 * Copyright (c) 2026 Eclipse ThreadX contributors
 *
 * This program and the accompanying materials are made available under the
 * terms of the MIT License which is available at
 * https://opensource.org/licenses/MIT.
 *
 * SPDX-License-Identifier: MIT
 **************************************************************************/

#define FX_SOURCE_CODE
#include "fx_api.h"
#include "fx_file.h"

#if !defined(FX_DONT_UPDATE_OPEN_FILES) && (defined(FX_UPDATE_FILE_SIZE_ON_ALLOCATE) || defined(FX_ENABLE_FAULT_TOLERANT))
VOID _fx_file_update_allocated_readers(FX_FILE *file_ptr)
{
FX_MEDIA *media_ptr = file_ptr -> fx_file_media_ptr;
FX_FILE  *reader = media_ptr -> fx_media_opened_file_list;
ULONG     count;

    for (count = media_ptr -> fx_media_opened_file_count; count; count--)
    {
        if ((reader != file_ptr) &&
            (reader -> fx_file_dir_entry.fx_dir_entry_log_sector == file_ptr -> fx_file_dir_entry.fx_dir_entry_log_sector) &&
            (reader -> fx_file_dir_entry.fx_dir_entry_byte_offset == file_ptr -> fx_file_dir_entry.fx_dir_entry_byte_offset))
        {
            /* Fast-open readers can have a zero cluster count even for a nonempty file. */
            if (reader -> fx_file_dir_entry.fx_dir_entry_cluster == 0)
            {
                reader -> fx_file_current_physical_cluster = file_ptr -> fx_file_first_physical_cluster;
                reader -> fx_file_consecutive_cluster = file_ptr -> fx_file_consecutive_cluster;
                reader -> fx_file_current_logical_sector = media_ptr -> fx_media_data_sector_start +
                    ((ULONG64)(file_ptr -> fx_file_first_physical_cluster - FX_FAT_ENTRY_START) * media_ptr -> fx_media_sectors_per_cluster);
            }
            reader -> fx_file_first_physical_cluster = file_ptr -> fx_file_first_physical_cluster;
            reader -> fx_file_last_physical_cluster = file_ptr -> fx_file_last_physical_cluster;
            reader -> fx_file_total_clusters = file_ptr -> fx_file_total_clusters;
            reader -> fx_file_current_available_size = file_ptr -> fx_file_current_available_size;
            reader -> fx_file_current_file_size = file_ptr -> fx_file_current_file_size;
            reader -> fx_file_dir_entry.fx_dir_entry_cluster = file_ptr -> fx_file_dir_entry.fx_dir_entry_cluster;
            reader -> fx_file_dir_entry.fx_dir_entry_file_size = file_ptr -> fx_file_current_file_size;
        }
        reader = reader -> fx_file_opened_next;
    }
}
#endif
