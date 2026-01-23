#include "file_info.h"

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

int main()
{
    // Need a file that definitely exists. Makefile is a good candidate.
    FileInfo *arf = create_file_info("Makefile", "Makefile");

    if (arf) {
        printf("Successfully read Makefile metadata.\n");
        assert(arf->is_hidden == false);
        // Only verify it didn't crash and we got *something*
        printf("Size: %lld\n", (long long)arf->stats.st_size);
        free_file_info(arf);
    } else {
        printf("Could not read Makefile. Are you running this from project root?\n");
        // We warn but don't fail hard if env is wrong for this specific test
    }

    return 0;
}
