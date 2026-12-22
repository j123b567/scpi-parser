---
title: SCPI_InitHeap()
category: parser
order: 800
---

```c
void
SCPI_InitHeap(
    scpi_t * context,
    char * error_info_heap,
    size_t error_info_heap_length);
```

Set memory for device-dependent error information, `error_info_heap_length` bytes. Call it after [`SCPI_Init()`]({{ site.baseurl }}/api/SCPI_Init).

Available only with `USE_DEVICE_DEPENDENT_ERROR_INFORMATION=1` and `USE_MEMORY_ALLOCATION_FREE=0`. With `USE_MEMORY_ALLOCATION_FREE=1`, `malloc` and `free` are used instead.

Usage example
---

```c
static char error_info_heap[256];

SCPI_InitHeap(&scpi_context, error_info_heap, sizeof (error_info_heap));
```
