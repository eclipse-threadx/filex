/***************************************************************************
 * Copyright (c) 2026 Eclipse ThreadX contributors
 *
 * SPDX-License-Identifier: MIT
 **************************************************************************/

#ifndef FX_STANDALONE_ENABLE
#include "tx_api.h"
#endif
#include "fx_api.h"
#ifdef FX_ENABLE_FAULT_TOLERANT
#include "fx_fault_tolerant.h"
#endif
#include "fx_ram_driver_test.h"
#include <stdio.h>
#include <string.h>

#define CHECK(expr) do {                     \
    if (!(expr))                             \
    {                                        \
        printf("Failed: %s\n", #expr);       \
        return(1);                           \
    }                                        \
} while (0)

static FX_MEDIA media;
static FX_FILE writer, reader, other;
static UCHAR cache[4096], data[3000], buffer[3000];
#ifdef FX_ENABLE_FAULT_TOLERANT
static UCHAR fault_buffer[FX_FAULT_TOLERANT_MINIMAL_BUFFER_SIZE];
#endif
#ifndef FX_STANDALONE_ENABLE
static TX_THREAD thread;
#endif

VOID _fx_ram_driver(FX_MEDIA *media_ptr);
void test_control_return(UINT status);

static UINT check_allocation(UINT best_effort, UINT read_mode)
{
ULONG actual;
UINT  status;
#if !defined(FX_DONT_UPDATE_OPEN_FILES) && (defined(FX_UPDATE_FILE_SIZE_ON_ALLOCATE) || defined(FX_ENABLE_FAULT_TOLERANT))
static FX_FILE second_reader;
#endif

    CHECK(fx_file_create(&media, "DATA") == FX_SUCCESS);
    CHECK(fx_file_open(&media, &writer, "DATA", FX_OPEN_FOR_WRITE) == FX_SUCCESS);
    status = fx_file_open(&media, &reader, "DATA", read_mode);
#ifdef FX_SINGLE_OPEN_LEGACY
    CHECK(status == FX_ACCESS_ERROR);
    CHECK(fx_file_close(&writer) == FX_SUCCESS);
    CHECK(fx_file_delete(&media, "DATA") == FX_SUCCESS);
    return(0);
#endif
    CHECK(status == FX_SUCCESS);
    CHECK(fx_file_allocate(&writer, 0) == FX_SUCCESS);
    CHECK(fx_file_read(&reader, buffer, 1, &actual) == FX_END_OF_FILE && actual == 0);
    if (best_effort)
    {
        CHECK(fx_file_best_effort_allocate(&writer, 6000, &actual) == FX_SUCCESS);
        CHECK(actual >= 6000);
    }
    else
    {
        CHECK(fx_file_allocate(&writer, 6000) == FX_SUCCESS);
    }
    CHECK(fx_file_write(&writer, data, sizeof(data)) == FX_SUCCESS);
    CHECK(fx_file_seek(&reader, 0) == FX_SUCCESS);
    status = fx_file_read(&reader, buffer, sizeof(buffer), &actual);
#ifdef FX_DONT_UPDATE_OPEN_FILES
    CHECK(status == FX_END_OF_FILE && actual == 0);
#else
    if ((status != FX_SUCCESS) || (actual != sizeof(buffer)))
    {
        printf("Read after allocation: status %u, bytes %lu\n", status, (unsigned long)actual);
        return(1);
    }
    CHECK(memcmp(buffer, data, sizeof(data)) == 0);
#if defined(FX_UPDATE_FILE_SIZE_ON_ALLOCATE) || defined(FX_ENABLE_FAULT_TOLERANT)
    CHECK(reader.fx_file_current_file_size == 6000);
    CHECK(fx_file_seek(&reader, 511) == FX_SUCCESS);
    CHECK(fx_file_open(&media, &second_reader, "DATA", read_mode) == FX_SUCCESS);
    CHECK(fx_file_seek(&second_reader, 2047) == FX_SUCCESS);
    CHECK(fx_file_allocate(&writer, 512) == FX_SUCCESS);
    CHECK(reader.fx_file_current_file_size == 6512);
    CHECK(fx_file_read(&reader, buffer, 1024, &actual) == FX_SUCCESS);
    CHECK(actual == 1024 && memcmp(buffer, data + 511, 1024) == 0);
    CHECK(fx_file_read(&second_reader, buffer, 13, &actual) == FX_SUCCESS);
    CHECK(actual == 13 && memcmp(buffer, data + 2047, 13) == 0);
    CHECK(fx_file_close(&second_reader) == FX_SUCCESS);
    CHECK(fx_file_allocate(&writer, 1024 * 1024) == FX_NO_MORE_SPACE);
    CHECK(reader.fx_file_current_file_size == 6512);
    CHECK(fx_file_best_effort_allocate(&writer, 1024 * 1024, &actual) == FX_SUCCESS);
    CHECK(actual > 0 && actual < 1024 * 1024);
    CHECK(reader.fx_file_current_file_size == 6512 + actual);
#endif
#endif
    CHECK(fx_file_read(&other, buffer, 1, &actual) == FX_END_OF_FILE && actual == 0);
    CHECK(fx_file_close(&reader) == FX_SUCCESS);
    CHECK(fx_file_close(&writer) == FX_SUCCESS);
    CHECK(fx_file_delete(&media, "DATA") == FX_SUCCESS);
    return(0);
}

static UINT run_test(void)
{
UINT i;

    for (i = 0; i < sizeof(data); i++)
    {
        data[i] = (UCHAR)(i % 251);
    }
    CHECK(fx_media_format(&media, _fx_ram_driver, ram_disk_memory_large, cache, sizeof(cache),
                          "RAM", 1, 32, 0, 256, 512, 1, 1, 1) == FX_SUCCESS);
    CHECK(fx_media_open(&media, "RAM", _fx_ram_driver, ram_disk_memory_large, cache, sizeof(cache)) == FX_SUCCESS);
#ifdef FX_ENABLE_FAULT_TOLERANT
    CHECK(fx_fault_tolerant_enable(&media, fault_buffer, sizeof(fault_buffer)) == FX_SUCCESS);
#endif
    CHECK(fx_file_create(&media, "OTHER") == FX_SUCCESS);
    CHECK(fx_file_open(&media, &other, "OTHER", FX_OPEN_FOR_READ) == FX_SUCCESS);
    CHECK(check_allocation(0, FX_OPEN_FOR_READ) == 0);
#ifdef FX_DISABLE_FAST_OPEN
    CHECK(check_allocation(1, FX_OPEN_FOR_READ) == 0);
#else
    CHECK(check_allocation(1, FX_OPEN_FOR_READ_FAST) == 0);
#endif
    CHECK(fx_file_close(&other) == FX_SUCCESS);
    CHECK(fx_media_close(&media) == FX_SUCCESS);
    return(0);
}

static VOID test_entry(ULONG input)
{
    FX_PARAMETER_NOT_USED(input);
    test_control_return(run_test());
}

#ifdef CTEST
void test_application_define(void *memory)
#else
void filex_file_allocate_reader_application_define(void *memory)
#endif
{
    fx_system_initialize();
#ifndef FX_STANDALONE_ENABLE
    tx_thread_create(&thread, "allocate reader", test_entry, 0, memory, 4096, 4, 4, TX_NO_TIME_SLICE, TX_AUTO_START);
#else
    FX_PARAMETER_NOT_USED(memory);
    test_entry(0);
#endif
}
