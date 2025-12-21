#include "lib_tar.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>

/**
 * Checks whether the archive is valid.
 *
 * Each non-null header of a valid archive has:
 *  - a magic value of "ustar" and a null,
 *  - a version value of "00" and no null,
 *  - a correct checksum
 *
 * @param tar_fd A file descriptor pointing to the start of a file supposed to contain a tar archive.
 *
 * @return a zero or positive value if the archive is valid, representing the number of non-null headers in the archive,
 *         -1 if the archive contains a header with an invalid magic value,
 *         -2 if the archive contains a header with an invalid version value,
 *         -3 if the archive contains a header with an invalid checksum value
 */
int check_archive(int tar_fd) {
    // TODO
    tar_header_t header;
    int count = 0;

    // se placer au début du fichier TAR
    lseek(tar_fd, 0, SEEK_SET);

    while (1) {
        if (read(tar_fd, &header, sizeof(tar_header_t)) != sizeof(tar_header_t)){
            return -3;
        }

        // tester si le header est nul (du coup la fin du fichier TAR)
        int empty = 1;
        for (int i = 0;i < 512; i++){
            if (((unsigned char*)&header)[i] != 0){
                empty = 0;
                break;
            }
        }
        if (empty){
            return count;
        }

        // verification pour magic
        if (memcmp(header.magic, TMAGIC, 5) != 0 || header.magic[5] != '\0'){
            return -1;
        }

        // verification pour version
        if (header.version[0] != '0' || header.version[1] != '0'){
            return -2;
        }

        // verification pour checksum (on additionne tout les octets du HEADER sauf ceux du cheksum)
        unsigned int sum = 0;
        unsigned char *bytes = (unsigned char *)&header;
        for (int i = 0;i < 512; i++){
            if (i >= 148 && i < 156){
                sum += ' ';
            }
            else{
                sum += bytes[i];
            }

        }
        
        // strtol permet de transformer une chaîne de caractères en un entier 
        char chkbuffer[9];
        memcpy(chkbuffer, header.chksum, 8);
        chkbuffer[8] = '\0';
        unsigned int var = strtol(chkbuffer, NULL, 8);
        if (sum != var){
            return -3;
        }
        count++;
        
        // skip les données du fichier
        int size = TAR_INT(header.size);
        int skip = ((size + 511) / 512) * 512;
        lseek(tar_fd, skip, SEEK_CUR);
    }
    return 0;
}


/**
 * Checks whether an entry exists in the archive.
 *
 * @param tar_fd A file descriptor pointing to the start of a valid tar archive file.
 * @param path A path to an entry in the archive.
 *
 * @return zero if no entry at the given path exists in the archive,
 *         any other value otherwise.
 */
int exists(int tar_fd, char *path) {
    tar_header_t header;

    lseek(tar_fd, 0, SEEK_SET);

    while (1){
        if (read(tar_fd, &header, sizeof(tar_header_t)) != sizeof(tar_header_t)){
            return 0;
        }


        // tester si le header est nul (du coup la fin du fichier TAR)
        int empty = 1;
        for (int i = 0;i < 512; i++){
            if (((unsigned char*)&header)[i] != 0){
                empty = 0;
                break;
            }
        }
        if (empty){
            return 0;
        }
        
        // comparer path avec le nom du header pour vérifier si il existe une entrée
        char namebuffer[101];
        memcpy(namebuffer, header.name, 100);
        namebuffer[100] = '\0';

        unsigned int i = 0;
        while (i < 100 && path[i] != '\0' && namebuffer[i] != '\0'){
            if (path[i] != namebuffer[i]){  // si différent -> break pour passer au prochain header
                break;
            }
            i++;
        }

        if (path[i] == '\0' && namebuffer[i] == '\0'){
            return 1;
        }
        
        int size = TAR_INT(header.size);
        int skip = ((size + 511) / 512) * 512;
        lseek(tar_fd, skip, SEEK_CUR);

    }

    return 0;
}

/**
 * Checks whether an entry exists in the archive and is a directory.
 *
 * @param tar_fd A file descriptor pointing to the start of a valid tar archive file.
 * @param path A path to an entry in the archive.
 *
 * @return zero if no entry at the given path exists in the archive or the entry is not a directory,
 *         any other value otherwise.
 */
int is_dir(int tar_fd, char *path) {
    tar_header_t header;

    lseek(tar_fd, 0, SEEK_SET);

    while (1){
        if (read(tar_fd, &header, sizeof(tar_header_t)) != sizeof(tar_header_t)){
            return 0;
        }


        // tester si le header est nul (du coup la fin du fichier TAR)
        int empty = 1;
        for (int i = 0;i < 512; i++){
            if (((unsigned char*)&header)[i] != 0){
                empty = 0;
                break;
            }
        }
        if (empty){
            return 0;
        }
        
        // comparer path avec le nom du header pour vérifier si il existe une entrée
        char namebuffer[101];
        memcpy(namebuffer, header.name, 100);
        namebuffer[100] = '\0';

        unsigned int i = 0;
        while (i < 100 && path[i] != '\0' && namebuffer[i] != '\0'){
            if (path[i] != namebuffer[i]){  // si différent -> break pour passer au prochain header
                break;
            }
            i++;
        }

        if (path[i] == '\0' && namebuffer[i] == '\0'){
            if (header.typeflag == DIRTYPE){  // la seule différence ici c'est qu'on vérifie le flag du header
                return 1;
            }
        }
        
        int size = TAR_INT(header.size);
        int skip = ((size + 511) / 512) * 512;
        lseek(tar_fd, skip, SEEK_CUR);

    }

    return 0;
}

/**
 * Checks whether an entry exists in the archive and is a file.
 *
 * @param tar_fd A file descriptor pointing to the start of a valid tar archive file.
 * @param path A path to an entry in the archive.
 *
 * @return zero if no entry at the given path exists in the archive or the entry is not a file,
 *         any other value otherwise.
 */
int is_file(int tar_fd, char *path) {
    tar_header_t header;

    lseek(tar_fd, 0, SEEK_SET);

    while (1){
        if (read(tar_fd, &header, sizeof(tar_header_t)) != sizeof(tar_header_t)){
            return 0;
        }


        // tester si le header est nul (du coup la fin du fichier TAR)
        int empty = 1;
        for (int i = 0;i < 512; i++){
            if (((unsigned char*)&header)[i] != 0){
                empty = 0;
                break;
            }
        }
        if (empty){
            return 0;
        }
        
        // comparer path avec le nom du header pour vérifier si il existe une entrée
        char namebuffer[101];
        memcpy(namebuffer, header.name, 100);
        namebuffer[100] = '\0';

        unsigned int i = 0;
        while (i < 100 && path[i] != '\0' && namebuffer[i] != '\0'){
            if (path[i] != namebuffer[i]){  // si différent -> break pour passer au prochain header
                break;
            }
            i++;
        }

        if (path[i] == '\0' && namebuffer[i] == '\0'){
            if (header.typeflag == REGTYPE || header.typeflag ==  AREGTYPE){  // la seule différence ici c'est qu'on vérifie le flag du header (deux choix REGTYPE ou AREGTYPE)
                return 1;
            }
        }
        
        int size = TAR_INT(header.size);
        int skip = ((size + 511) / 512) * 512;
        lseek(tar_fd, skip, SEEK_CUR);

    }

    return 0;
}


/**
 * Checks whether an entry exists in the archive and is a symlink.
 *
 * @param tar_fd A file descriptor pointing to the start of a valid tar archive file.
 * @param path A path to an entry in the archive.
 * @return zero if no entry at the given path exists in the archive or the entry is not symlink,
 *         any other value otherwise.
 */
int is_symlink(int tar_fd, char *path) {
    tar_header_t header;

    lseek(tar_fd, 0, SEEK_SET);

    while (1){
        if (read(tar_fd, &header, sizeof(tar_header_t)) != sizeof(tar_header_t)){
            return 0;
        }


        // tester si le header est nul (du coup la fin du fichier TAR)
        int empty = 1;
        for (int i = 0;i < 512; i++){
            if (((unsigned char*)&header)[i] != 0){
                empty = 0;
                break;
            }
        }
        if (empty){
            return 0;
        }
        
        // comparer path avec le nom du header pour vérifier si il existe une entrée
        char namebuffer[101];
        memcpy(namebuffer, header.name, 100);
        namebuffer[100] = '\0';

        unsigned int i = 0;
        while (i < 100 && path[i] != '\0' && namebuffer[i] != '\0'){
            if (path[i] != namebuffer[i]){  // si différent -> break pour passer au prochain header
                break;
            }
            i++;
        }

        if (path[i] == '\0' && namebuffer[i] == '\0'){
            if (header.typeflag == SYMTYPE){  // la seule différence ici c'est qu'on vérifie le flag du header
                return 1;
            }
        }
        
        int size = TAR_INT(header.size);
        int skip = ((size + 511) / 512) * 512;
        lseek(tar_fd, skip, SEEK_CUR);

    }

    return 0;
}

/**
 * Lists the entries at a given path in the archive.
 * list() does *not* recurse into the directories listed at the given path.
 * If the path is NULL, it lists the entries at the root of the archive.
 *
 * Example:
 *  dir/          list(..., "dir/", ...) lists "dir/a", "dir/b", "dir/c/" and "dir/e/"
 *   ├── a
 *   ├── b
 *   ├── c/
 *   │   └── d
 *   └── e/
 *
 * @param tar_fd A file descriptor pointing to the start of a valid tar archive file.
 * @param path A path to an entry in the archive. If the entry is a symlink, it must be resolved to its linked-to entry.
 * @param entries An array of char arrays, each one is long enough to contain a tar entry path.
 * @param no_entries An in-out argument.
 *                   The caller set it to the number of entries in `entries`.
 *                   The callee set it to the number of entries listed.
 *
 * @return zero if no directory at the given path exists in the archive,
 *         1 in case of success,
 *         -1 in case of error.
 */

int list(int tar_fd, char *path, char **entries, size_t *no_entries) {
    struct posix_header hdr;
    size_t max = *no_entries;
    size_t count = 0;
    int found_dir = 0;

    if (!path){
        path = "";
    }

    size_t path_len = strlen(path);
    

    if (lseek(tar_fd, 0, SEEK_SET) < 0)
        return -1;

    while (read(tar_fd, &hdr, 512) == 512) {

        // test fin d'archive
        const unsigned char *p = (const unsigned char *)&hdr;
        int is_zero = 1;
        for (int i = 0; i < 512; i++){
            if (p[i] != 0){
                is_zero = 0;
                break;
            }
        }

        if (is_zero) break;
        size_t size = strtol(hdr.size, NULL, 8);
        const char *name = hdr.name;

        // vérifie si l'entrée correspond au path lui-même
        if (strcmp(name, path) == 0 && hdr.typeflag == '5')
            found_dir = 1;

        // vérifie si l'entrée est un enfant direct
        const char *rest = name + path_len;
        if (path_len == 0){
            const char *slash = strchr(rest, '/');
            if (!slash || slash == rest + strlen(rest) - 1){
                if (count < max) strcpy(entries[count], name);
                count++;
                found_dir = 1;
            }
        }else {
            if (strncmp(name, path, path_len) == 0 && strcmp(name, path)!= 0){
                if (*rest &&
                (strchr(rest, '/') == rest + strlen(rest) - 1 ||
                strchr(rest, '/') == NULL)){
                    if (count < max) {
                        strcpy(entries[count], name);
                    }
                    count++;
                    found_dir = 1;
                }
            }
        }
            

        // skip le contenu du file
        off_t skip = ((size + 512 - 1) / 512) * 512;
        if (lseek(tar_fd, skip, SEEK_CUR) < 0)
            return -1;
    }

    if (!found_dir)
        return 0;

    *no_entries = count;
    return 1;
}

/**
 * Adds a file at the end of the archive, at the archive's root level.
 * The archive's metadata must be updated accordingly.
 * For the file header, only the name, size, typeflag, magic value (to "ustar"), version value (to "00") and checksum fields need to be correctly set.
 *
 * @param tar_fd A file descriptor pointing to the start of a valid tar archive file.
 * @param filename The name of the file to add. If an entry already exists with the same name, the file is not written, and the function returns -1.
 * @param src A source buffer containing the file content to add.
 * @param len The length of the source buffer.
 *
 * @return 0 if the file was added successfully,
 *         -1 if the archive already contains an entry at the given path,
 *         -2 if an error occurred
 */
int add_file(int tar_fd, char *filename, uint8_t *src, size_t len) {
    struct posix_header hdr;
    char block[512];

    // vérifie si le fichier existe déjà
    if (lseek(tar_fd, 0, SEEK_SET) < 0)
        return -2;

    while (read(tar_fd, &hdr, 512) == 512) {
        if (memcmp(&hdr, block, 512) == 0)
            break;

        if (strcmp(hdr.name, filename) == 0)
            return -1;

        size_t size = strtol(hdr.size, NULL, 8);
        off_t skip = ((size + 511) / 512) * 512;
        lseek(tar_fd, skip, SEEK_CUR);
    }

    // recule pour écriture avant les 2 blocs nuls
    if (lseek(tar_fd, -1024, SEEK_CUR) < 0)
        return -2;

    // construit le header tar
    memset(&hdr, 0, sizeof(hdr));
    strncpy(hdr.name, filename, 100);
    snprintf(hdr.size, 12, "%011o", (unsigned int)len);
    hdr.typeflag = '0';
    memcpy(hdr.magic, "ustar", 6);
    memcpy(hdr.version, "00", 2);


    // calcul checksum
    memset(hdr.chksum, ' ', 8);
    unsigned int sum = 0;
    unsigned char *p = (unsigned char *)&hdr;
    for (int i = 0; i < 512; i++)
        sum += p[i];
    snprintf(hdr.chksum, 8, "%06o", sum);
    hdr.chksum[6] = '\0';
    hdr.chksum[7] = ' ';

    //écrit le header
    if (write(tar_fd, &hdr, 512) != 512)
        return -2;

    // écit le contenu
    if (write(tar_fd, src, len) != (ssize_t)len)
        return -2;

    size_t pad = (512 - (len % 512)) % 512;
    char zero[512] = {0};
    write(tar_fd, zero, pad);

    // écrit les 2 blocs nuls de fin
    write(tar_fd, zero, 512);
    write(tar_fd, zero, 512);

    return 0;
}