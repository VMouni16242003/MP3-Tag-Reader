#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NUM_TAGS 6

const char *frame_ids[NUM_TAGS] = {"TIT2", "TPE1", "TALB", "TYER", "TCON", "TCOM"};
const char *tag_names[NUM_TAGS] = {"Title", "Artist", "Album", "Year", "Genre", "Composer"};

void viewtag(const char *filename)
{
    FILE *fptr = fopen(filename, "r");
    if (!fptr)
    {
        printf("Cannot open file!\n");
        return;
    }

    fseek(fptr, 10, SEEK_SET); // Skip 10-byte ID3 header

    printf("\n--- MP3 Tag Information ---\n");
    while (1)
    {
        char frame_id[5] = {0};
        unsigned char size_bytes[4];
        unsigned char flags[2];

        fread(frame_id, 1, 4, fptr);   // Read 4-byte Frame ID
        fread(size_bytes, 1, 4, fptr); // Read 4-byte Size
        fread(flags, 1, 2, fptr);      // Read 2-byte Flags

        if (frame_id[0] == 0)
        {
            break;
        } 

        int size = (size_bytes[0] << 24) | (size_bytes[1] << 16) | (size_bytes[2] << 8) | size_bytes[3];

        char *data = (char *)malloc(size + 1);
        fread(data, 1, size, fptr);
        data[size] = '\0';

        char *text = data + 1;

        for (int i = 0; i < NUM_TAGS; i++)
        {
            if (strcmp(frame_id, frame_ids[i]) == 0)
            {
                printf("%-10s: %s\n", tag_names[i], text);
                break;
            }
        }

        free(data);
    }

    fclose(fptr);
}

void edittag(const char *filename)
{
    FILE *oldf = fopen(filename, "r");
    if (!oldf)
    {
        printf("Cannot open file for reading!\n");
        return;
    }

    char tempname[30];
    strcpy(tempname, "temp_edit.mp3");
    FILE *newf = fopen(tempname, "w");
    if (!newf)
    {
        printf("Cannot create new file!\n");
        fclose(oldf);
        return;
    }

    printf("\nSelect tag to edit:\n");
    for (int i = 0; i < NUM_TAGS; i++)
    {
        printf("%d. %s\n", i + 1, tag_names[i]);
    }

    int choice;
    printf("Enter option (1-6): ");
    scanf("%d", &choice);
    getchar();

    if (choice < 1 || choice > NUM_TAGS)
    {
        printf("Invalid choice!\n");
        fclose(oldf);
        fclose(newf);
        remove(tempname);
        return;
    }

    char new_text[200];
    printf("Enter new %s: ", tag_names[choice - 1]);
    fgets(new_text, sizeof(new_text), stdin);
    new_text[strcspn(new_text, "\n")] = '\0';

    //Copy 10-byte header
    unsigned char header[10];
    fread(header, 1, 10, oldf);
    fwrite(header, 1, 10, newf);

    //Process each frame
    while (1)
    {
        char frame_id[5] = {0};
        unsigned char size_bytes[4];
        unsigned char flags[2];

        fread(frame_id, 1, 4, oldf);   // Read Frame ID
        fread(size_bytes, 1, 4, oldf); // Read Size
        fread(flags, 1, 2, oldf);      // Read Flags

        if (frame_id[0] == 0)
            break; // End of tag section

        int size = (size_bytes[0] << 24) | (size_bytes[1] << 16) | (size_bytes[2] << 8) | size_bytes[3];

        char *data = (char *)malloc(size);
        fread(data, 1, size, oldf);

        if (strcmp(frame_id, frame_ids[choice - 1]) == 0)
        {
            //updated tag
            fwrite(frame_id, 1, 4, newf);

            int new_size = strlen(new_text) + 1;
            unsigned char new_size_bytes[4];
            new_size_bytes[0] = (new_size >> 24) & 0xFF;
            new_size_bytes[1] = (new_size >> 16) & 0xFF;
            new_size_bytes[2] = (new_size >> 8) & 0xFF;
            new_size_bytes[3] = new_size & 0xFF;

            fwrite(new_size_bytes, 1, 4, newf);
            fwrite(flags, 1, 2, newf);

            unsigned char encoding = 0;
            fwrite(&encoding, 1, 1, newf);
            fwrite(new_text, 1, strlen(new_text), newf);
        }
        else
        {
            // Copy old tag as it is
            fwrite(frame_id, 1, 4, newf);
            fwrite(size_bytes, 1, 4, newf);
            fwrite(flags, 1, 2, newf);
            fwrite(data, 1, size, newf);
        }

        free(data);
    }

    // Copy remaining data
    char buffer[1024];
    size_t bytes;
    while ((bytes = fread(buffer, 1, sizeof(buffer), oldf)) > 0)
    {
        fwrite(buffer, 1, bytes, newf);
    }
    fclose(oldf);
    fclose(newf);

    remove(filename);
    rename(tempname, filename);

    printf("%s tag updated successfully!\n", tag_names[choice - 1]);
}

int main()
{
    char filename[50];
    printf("Enter MP3 file name: ");
    scanf("%s", filename);

    int len = strlen(filename);
    if (len < 5 || strcasecmp(filename + len - 4, ".mp3") != 0)
    {
        printf("Invalid file name! Must end with .mp3\n");
        return 0;
    }

    int choice;
    do
    {
        printf("\n---- Menu ----\n");
        printf("1. View\n");
        printf("2. Edit Tag\n");
        printf("3. Exit\n");
        printf("Enter option: ");
        scanf("%d", &choice);

        switch (choice)
        {
        case 1:
            viewtag(filename);
            break;
        case 2:
            edittag(filename);
            break;
        case 3:
            printf("Exiting...\n");
            break;
        default:
            printf("Invalid input!\n");
        }
    } while (choice != 3);

    return 0;
}