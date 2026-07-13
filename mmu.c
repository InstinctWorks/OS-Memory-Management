
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <limits.h>

#define PAGE_SIZE 256
#define NUM_PAGES 256
#define TLB_SIZE 16

typedef struct {
    int page;
    int frame;
} TLBEntry;

int main(int argc, char *argv[]) {
    
    // Debug: validate arguments
    if (argc < 4) {
        fprintf(stderr, "Usage: %s <numFrames> <BACKING_STORE.bin> <addresses.txt>\n", argv[0]);
        return 1;
    }

    int numFrames = atoi(argv[1]);

    // Debug: validate numFrames
    if (numFrames <= 0 || numFrames > NUM_PAGES) {
        fprintf(stderr, "Invalid numFrames (%d). Must be between 1 and %d.\n", numFrames, NUM_PAGES);
        return 1;
    }

    const char *store_file = argv[2];
    const char *addr_file = argv[3];

    // Page table: -1 = not in memory
    int page_table[NUM_PAGES];
    for (int i = 0; i < NUM_PAGES; ++i) page_table[i] = -1;

    // Allocate physical memory dynamically based on numFrames
    size_t phys_size = (size_t)numFrames * PAGE_SIZE;
    unsigned char *physical_memory = malloc(phys_size);
    if (!physical_memory) {
        perror("malloc physical_memory");  // Debug: print error
        return 1;
    }

    // Frame -> page reverse map (-1 if free)
    int *frame_to_page = malloc(sizeof(int) * numFrames);
    if (!frame_to_page) { free(physical_memory); perror("malloc frame_to_page"); return 1; }
    for (int i = 0; i < numFrames; ++i) frame_to_page[i] = -1;

    // LRU tracker: stores usage time for each frame
    int *frame_usage = malloc(sizeof(int) * numFrames);
    if (!frame_usage) { free(physical_memory); free(frame_to_page); perror("malloc frame_usage"); return 1; }
    for (int i = 0; i < numFrames; ++i) frame_usage[i] = -1;

    // TLB 
    TLBEntry tlb[TLB_SIZE];
    for (int i = 0; i < TLB_SIZE; ++i) { tlb[i].page = -1; tlb[i].frame = -1; }
    int tlb_index = 0; // FIFO index

    int next_free_frame = 0;
    int logical_count = 0;
    int page_faults = 0;
    int tlb_hits = 0;
    int time_counter = 0;

    // Open backing store and addresses
    FILE *f_store = fopen(store_file, "rb");
    if (!f_store) {
        fprintf(stderr, "Failed to open %s\n", store_file);
        free(physical_memory); free(frame_to_page); free(frame_usage);
        return 1;
    }

    FILE *f_addr = fopen(addr_file, "r");
    if (!f_addr) {
        fprintf(stderr, "Failed to open %s\n", addr_file);
        fclose(f_store); free(physical_memory); free(frame_to_page); free(frame_usage);
        return 1;
    }

    // Output file 
    char output_name[64];
    snprintf(output_name, sizeof(output_name), "output%d.csv", numFrames);
    FILE *csv = fopen(output_name, "w");
    if (!csv) {
        fprintf(stderr, "Failed to open %s for writing\n", output_name);
        fclose(f_addr); fclose(f_store); free(physical_memory); free(frame_to_page); free(frame_usage);
        return 1;
    }

    unsigned int logical_address;
    while (fscanf(f_addr, "%u", &logical_address) == 1) {
        logical_count++;
        unsigned int logical16 = logical_address & 0xFFFFu;
        unsigned int page = (logical16 >> 8) & 0xFFu;
        unsigned int offset = logical16 & 0xFFu;

        int frame = -1;

        // Check TLB
        for (int i = 0; i < TLB_SIZE; ++i) {
            if (tlb[i].page == (int)page) {
                frame = tlb[i].frame;
                tlb_hits++;
                break;
            }
        }

        // If TLB miss then check page table
        if (frame == -1) {
            frame = page_table[page];

            // Page fault
            if (frame == -1) {
                page_faults++;

                // a) Check for free frame
                if (next_free_frame < numFrames) {
                    frame = next_free_frame++;
                } else {
                    // Evict LRU frame
                    int lru_frame = 0;
                    int min_time = frame_usage[0];
                    for (int f = 1; f < numFrames; ++f) {
                        if (frame_usage[f] < min_time) {
                            min_time = frame_usage[f];
                            lru_frame = f;
                        }
                    }

                    // Evict page mapped to lru_frame
                    int old_page = frame_to_page[lru_frame];
                    if (old_page != -1) {
                        page_table[old_page] = -1;
                        // Invalidate any TLB entries that reference old_page
                        for (int t = 0; t < TLB_SIZE; ++t) {
                            if (tlb[t].page == old_page) {
                                tlb[t].page = -1;
                                tlb[t].frame = -1;
                            }
                        }
                    }
                    frame = lru_frame;
                }

                // Read page from backing store into chosen frame
                if (fseek(f_store, (long)page * PAGE_SIZE, SEEK_SET) != 0) {
                    fprintf(stderr, "Error seeking backing store\n");
                    fclose(csv); fclose(f_addr); fclose(f_store);
                    free(physical_memory); free(frame_to_page); free(frame_usage);
                    return 1;
                }

                size_t read = fread(physical_memory + (size_t)frame * PAGE_SIZE, 1, PAGE_SIZE, f_store);
                
                if (read != PAGE_SIZE) {
                    fprintf(stderr, "Error reading page %u from backing store (read %zu bytes)\n", page, read);
                    fclose(csv); fclose(f_addr); fclose(f_store);
                    free(physical_memory); free(frame_to_page); free(frame_usage);
                    return 1;
                }

                // update Mappings
                page_table[page] = frame;
                frame_to_page[frame] = page;
            }

            // Update TLB using FIFO (on TLB miss)
            tlb[tlb_index].page = (int)page;
            tlb[tlb_index].frame = frame;
            tlb_index = (tlb_index + 1) % TLB_SIZE;
        }

        // Update LRU usage for this frame (access time)
        frame_usage[frame] = time_counter++;

        // Calculate physical address and value 
        unsigned int physical_address = (unsigned int)frame * PAGE_SIZE + offset;
        signed char value = (signed char)physical_memory[physical_address];

        // Write to CSV
        fprintf(csv, "%u,%u,%d\n", logical16, physical_address, (int)value);
    }

    // Calculate rates
    double page_fault_rate = 0.0;
    double tlb_hit_rate = 0.0;
    if (logical_count > 0) {
        page_fault_rate = ((double)page_faults / (double)logical_count) * 100.0;
        tlb_hit_rate = ((double)tlb_hits / (double)logical_count) * 100.0;
    }

    // Print stats
    fprintf(csv, "Page Faults Rate,%.2f%%,\n", page_fault_rate);
    fprintf(csv, "TLB Hits Rate,%.2f%%,", tlb_hit_rate);

    // Cleanup
    fclose(csv);
    fclose(f_addr);
    fclose(f_store);
    free(physical_memory);
    free(frame_to_page);
    free(frame_usage);

    return 0;
}
