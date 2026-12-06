/*
 * iat.c - swap one Windows function the game calls for a replacement.
 *
 * Every program has an import table: a list of the Windows functions it
 * uses, filled in with their addresses when it starts. Replacing one address
 * there makes the game call the replacement instead. The replacement usually
 * fixes up the arguments and then calls the original, which iat_hook returns.
 *
 * Only the game's own table is touched, in memory. Nothing on disk changes,
 * and other programs are not affected.
 */
#include "panorama.h"

/*
 * In `module`, replace the import `dll`!`function` with `replacement`.
 * Returns the original function, or NULL if the game doesn't import it.
 */
void *iat_hook(HMODULE module, const char *dll, const char *function, void *replacement)
{
    BYTE *base = (BYTE *)module;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
    IMAGE_DATA_DIRECTORY *dir = &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    IMAGE_IMPORT_DESCRIPTOR *imp;
    IMAGE_THUNK_DATA *slot, *name;
    void *expected, *original;
    DWORD protect;
    int match;

    if (!dir->VirtualAddress)
        return NULL;
    expected = (void *)GetProcAddress(GetModuleHandleA(dll), function);

    for (imp = (IMAGE_IMPORT_DESCRIPTOR *)(base + dir->VirtualAddress); imp->Name; imp++) {
        if (lstrcmpiA((char *)(base + imp->Name), dll))
            continue;

        slot = (IMAGE_THUNK_DATA *)(base + imp->FirstThunk);
        name = imp->OriginalFirstThunk ? (IMAGE_THUNK_DATA *)(base + imp->OriginalFirstThunk) : NULL;

        for (; slot->u1.Function; slot++) {
            /* match by address, or by name when the game still has the name list */
            match = expected && (void *)slot->u1.Function == expected;
            if (!match && name && !IMAGE_SNAP_BY_ORDINAL(name->u1.Ordinal))
                match = !lstrcmpA((char *)((IMAGE_IMPORT_BY_NAME *)(base + name->u1.AddressOfData))->Name, function);
            if (name)
                name++;
            if (!match)
                continue;

            original = (void *)slot->u1.Function;
            VirtualProtect(&slot->u1.Function, sizeof(void *), PAGE_READWRITE, &protect);
            slot->u1.Function = (ULONG_PTR)replacement;
            VirtualProtect(&slot->u1.Function, sizeof(void *), protect, &protect);
            return original;
        }
    }
    return NULL;
}
