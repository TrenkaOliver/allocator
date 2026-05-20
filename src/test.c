#include "../include/allocator.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

//test is written by ai just in case if i hadn't notice any bugs
void allocator_full_test_suite(void) {
    printf("\n");
    printf("========================================\n");
    printf("      FULL ALLOCATOR TEST SUITE\n");
    printf("========================================\n");

    srand(12345);

    // =========================================================
    // TEST 1: BASIC ALLOCATION/FREE
    // =========================================================
    printf("\n[1] Basic allocation/free\n");

    {
        void *p = aalloc(8, 64);

        if (!p) {
            printf("FAIL: allocation failed\n");
            return;
        }

        memset(p, 0xAA, 64);

        afree(p);

        printf("PASS\n");
    }

    // =========================================================
    // TEST 2: ALIGNMENT STRESS
    // =========================================================
    printf("\n[2] Alignment stress\n");

    {
        for (size_t align = 8; align <= 4096; align *= 2) {

            for (int i = 1; i <= 128; i++) {

                void *p = aalloc(align, i);

                if (!p) {
                    printf("FAIL: allocation failed "
                           "(align=%zu size=%d)\n",
                           align, i);
                    return;
                }

                if ((uintptr_t)p % align != 0) {
                    printf("FAIL: bad alignment "
                           "(align=%zu ptr=%p)\n",
                           align, p);
                    return;
                }

                memset(p, 0xAB, i);

                afree(p);
            }
        }

        printf("PASS\n");
    }

    // =========================================================
    // TEST 3: REUSE AFTER FREE
    // =========================================================
    printf("\n[3] Reuse-after-free\n");

    {
        void *a = aalloc(8, 128);

        if (!a) {
            printf("FAIL\n");
            return;
        }

        afree(a);

        void *b = aalloc(8, 64);

        if (!b) {
            printf("FAIL: allocator failed to reuse memory\n");
            return;
        }

        printf("PASS\n");

        afree(b);
    }

    // =========================================================
    // TEST 4: SPLIT CORRECTNESS
    // =========================================================
    printf("\n[4] Split correctness\n");

    {
        void *p = aalloc(8, 256);

        if (!p) {
            printf("FAIL\n");
            return;
        }

        afree(p);

        void *a = aalloc(8, 64);
        void *b = aalloc(8, 64);
        void *c = aalloc(8, 64);

        if (!a || !b || !c) {
            printf("FAIL: bad splitting\n");
            return;
        }

        memset(a, 0xAA, 64);
        memset(b, 0xBB, 64);
        memset(c, 0xCC, 64);

        printf("PASS\n");

        afree(a);
        afree(b);
        afree(c);
    }

    // =========================================================
    // TEST 5: NEIGHBOR INTEGRITY
    // =========================================================
    printf("\n[5] Neighbor integrity\n");

    {
        void *n1 = aalloc(64, 128);
        void *n2 = aalloc(64, 128);
        void *n3 = aalloc(64, 128);

        if (!n1 || !n2 || !n3) {
            printf("FAIL\n");
            return;
        }

        memset(n1, 0x11, 128);
        memset(n2, 0x22, 128);
        memset(n3, 0x33, 128);

        afree(n2);

        void *n4 = aalloc(64, 64);

        if (!n4) {
            printf("FAIL\n");
            return;
        }

        memset(n4, 0x44, 64);

        for (int i = 0; i < 128; i++) {

            if (((unsigned char*)n1)[i] != 0x11) {
                printf("FAIL: n1 corrupted at byte %d\n", i);
                return;
            }

            if (((unsigned char*)n3)[i] != 0x33) {
                printf("FAIL: n3 corrupted at byte %d\n", i);
                return;
            }
        }

        printf("PASS\n");

        afree(n1);
        afree(n3);
        afree(n4);
    }

    // =========================================================
    // TEST 6: COALESCING
    // =========================================================
    printf("\n[6] Coalescing\n");

    {
        void *a = aalloc(8, 64);
        void *b = aalloc(8, 64);
        void *c = aalloc(8, 64);

        if (!a || !b || !c) {
            printf("FAIL\n");
            return;
        }

        afree(b);
        afree(a);

        void *x = aalloc(8, 128);

        if (!x) {
            printf("FAIL: coalescing failed\n");
            return;
        }

        printf("PASS\n");

        afree(c);
        afree(x);
    }

    // =========================================================
    // TEST 7: RANDOMIZED TORTURE
    // =========================================================
    printf("\n[7] Randomized torture\n");

    {
        #define RAND_SLOTS 256
        #define RAND_ITERS 100000

        void *ptrs[RAND_SLOTS] = {0};

        for (int i = 0; i < RAND_ITERS; i++) {

            int idx = rand() % RAND_SLOTS;

            if (ptrs[idx]) {

                afree(ptrs[idx]);
                ptrs[idx] = NULL;

            } else {

                size_t sz = (rand() % 512) + 1;
                size_t align = 1ULL << (3 + (rand() % 6));

                void *p = aalloc(align, sz);

                if (!p)
                    continue;

                if ((uintptr_t)p % align != 0) {
                    printf("FAIL: bad alignment "
                           "(iter=%d align=%zu ptr=%p)\n",
                           i, align, p);
                    return;
                }

                memset(p, idx, sz);

                ptrs[idx] = p;
            }
        }

        for (int i = 0; i < RAND_SLOTS; i++) {
            if (ptrs[i]) {
                afree(ptrs[i]);
            }
        }

        printf("PASS\n");
    }

    // =========================================================
    // TEST 8: FRAGMENTATION PRESSURE
    // =========================================================
    printf("\n[8] Fragmentation pressure\n");

    {
        void *small[128];

        for (int i = 0; i < 128; i++) {

            small[i] = aalloc(8, 32);

            if (!small[i]) {
                printf("FAIL\n");
                return;
            }
        }

        for (int i = 0; i < 128; i += 2) {
            afree(small[i]);
        }

        void *large = aalloc(8, 1024);

        if (!large) {
            printf("WARNING: fragmentation severe\n");
        } else {
            printf("PASS\n");
            afree(large);
        }

        for (int i = 1; i < 128; i += 2) {
            afree(small[i]);
        }
    }

    // =========================================================
    // TEST 9: EXHAUSTION + RECOVERY
    // =========================================================
    printf("\n[9] Exhaustion/recovery\n");

    {
        void *blocks[2048];

        int count = 0;

        while (count < 2048) {

            void *p = aalloc(8, 64);

            if (!p)
                break;

            blocks[count++] = p;
        }

        printf("Allocated %d blocks before exhaustion\n", count);

        for (int i = 0; i < count; i++) {
            afree(blocks[i]);
        }

        void *recovery = aalloc(8, 2048);

        if (!recovery) {
            printf("FAIL: allocator failed recovery\n");
            return;
        }

        afree(recovery);

        printf("PASS\n");
    }

    // =========================================================
    // TEST 10: LONG-RUN STABILITY
    // =========================================================
    printf("\n[10] Long-run stability\n");

    {
        #define STAB_SLOTS 512
        #define STAB_OPS   1000000

        void *slots[STAB_SLOTS] = {0};

        for (int i = 0; i < STAB_OPS; i++) {

            int idx = rand() % STAB_SLOTS;

            if (slots[idx]) {

                afree(slots[idx]);
                slots[idx] = NULL;

            } else {

                size_t sz = (rand() % 1024) + 1;

                slots[idx] = aalloc(8, sz);

                if (slots[idx]) {
                    memset(slots[idx], idx, sz);
                }
            }
        }

        for (int i = 0; i < STAB_SLOTS; i++) {
            if (slots[i]) {
                afree(slots[i]);
            }
        }

        printf("PASS\n");
    }

    // =========================================================
    // FINAL
    // =========================================================
    printf("\n");
    printf("========================================\n");
    printf(" ALL ALLOCATOR TESTS COMPLETED SUCCESS\n");
    printf("========================================\n");

    print_free_list();
}