#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "print_elf.h"

int host_class;
int ei_class, ei_data;

int
host_is_little_endian (void)
{
    uint16_t value = 0x0102;
    const unsigned char *bytes = (const unsigned char *)&value;
    return (int) bytes[0];
}

int
is_elf (FILE * elf_file)
{
	char * buffer = malloc (4 * sizeof (char));
	if (elf_file != NULL)
	{
		fseek (elf_file, 0, SEEK_SET);
		fread (buffer, 1, 4, elf_file);
		if (memcmp (buffer, "\x7f" "ELF", 4) == 0)
		{
			free (buffer);
			return 0;
		}
	}
	free (buffer);
	return 1;
}

int
get_ei_class (FILE * elf_file)
{
	char * e_ident = malloc (EI_NIDENT * sizeof (char));
	fseek (elf_file, 0, SEEK_SET);
	fread (e_ident, 1, EI_NIDENT, elf_file);
	int ei_class = e_ident[EI_CLASS];
	free (e_ident);
	return ei_class;
}

int
get_ei_data (FILE * elf_file)
{
	char * e_ident = malloc (EI_NIDENT * sizeof (char));
	fseek (elf_file, 0, SEEK_SET);
	fread (e_ident, sizeof (char), EI_NIDENT, elf_file);
	int ei_data = e_ident[EI_DATA];
	free (e_ident);
	return ei_data;
}

void
print_e_ident (FILE * elf_file)
{
	char * e_ident = malloc (EI_NIDENT * sizeof (char));
	fseek (elf_file, 0, SEEK_SET);
	fread (e_ident, sizeof (char), EI_NIDENT, elf_file);
	switch (e_ident[EI_CLASS])
	{
	case ELFCLASSNONE:
		printf (macro_to_string (EI_CLASS) "\t" macro_to_string (ELFCLASSNONE) "\n");
		break;
	case ELFCLASS32:
		printf (macro_to_string (EI_CLASS) "\t" macro_to_string (ELFCLASS32) "\n");
		break;
	case ELFCLASS64:
		printf (macro_to_string (EI_CLASS) "\t" macro_to_string (ELFCLASS64) "\n");
		break;
	}
	switch (e_ident[EI_DATA])
	{
	case ELFDATANONE:
		printf (macro_to_string (EI_DATA) "\t" macro_to_string (ELFDATANONE) "\n");
		break;
	case ELFDATA2LSB:
		printf (macro_to_string (EI_DATA) "\t" macro_to_string (ELFDATA2LSB) "\n");
		break;
	case ELFDATA2MSB:
		printf (macro_to_string (EI_DATA) "\t" macro_to_string (ELFDATA2MSB) "\n");
		break;
	}
	printf (macro_to_string (EI_OSABI) "\t%d\n", e_ident[EI_OSABI]);
	printf (macro_to_string (EI_ABIVERSION) "\t%d\n", e_ident[EI_ABIVERSION]);
}

void
get_elf32_header (FILE * elf_file, Elf32_Ehdr * ehdr)
{
	fseek (elf_file, 0, SEEK_SET);
	fread (ehdr, 1, sizeof (Elf32_Ehdr), elf_file);
	if (host_class != ei_class)
	{
		ehdr->e_type		= __builtin_bswap16 (ehdr->e_type);
		ehdr->e_machine		= __builtin_bswap16 (ehdr->e_machine);
		ehdr->e_version		= __builtin_bswap32 (ehdr->e_version);
		ehdr->e_entry		= __builtin_bswap32 (ehdr->e_entry);
		ehdr->e_phoff		= __builtin_bswap32 (ehdr->e_phoff);
		ehdr->e_shoff		= __builtin_bswap32 (ehdr->e_shoff);
		ehdr->e_flags		= __builtin_bswap32 (ehdr->e_flags);
		ehdr->e_ehsize		= __builtin_bswap16 (ehdr->e_ehsize);
		ehdr->e_phentsize	= __builtin_bswap16 (ehdr->e_phentsize);
		ehdr->e_phnum		= __builtin_bswap16 (ehdr->e_phnum);
		ehdr->e_shentsize	= __builtin_bswap16 (ehdr->e_shentsize);
		ehdr->e_shnum		= __builtin_bswap16 (ehdr->e_shnum);
		ehdr->e_shstrndx	= __builtin_bswap16 (ehdr->e_shstrndx);
	}
}

void
get_elf64_header (FILE * elf_file, Elf64_Ehdr * ehdr)
{
	fseek (elf_file, 0, SEEK_SET);
	fread (ehdr, 1, sizeof (Elf64_Ehdr), elf_file);
	if (host_class != ei_class)
	{
		ehdr->e_type		= __builtin_bswap16 (ehdr->e_type);
		ehdr->e_machine		= __builtin_bswap16 (ehdr->e_machine);
		ehdr->e_version		= __builtin_bswap32 (ehdr->e_version);
		ehdr->e_entry		= __builtin_bswap64 (ehdr->e_entry);
		ehdr->e_phoff		= __builtin_bswap64 (ehdr->e_phoff);
		ehdr->e_shoff		= __builtin_bswap64 (ehdr->e_shoff);
		ehdr->e_flags		= __builtin_bswap32 (ehdr->e_flags);
		ehdr->e_ehsize		= __builtin_bswap16 (ehdr->e_ehsize);
		ehdr->e_phentsize	= __builtin_bswap16 (ehdr->e_phentsize);
		ehdr->e_phnum		= __builtin_bswap16 (ehdr->e_phnum);
		ehdr->e_shentsize	= __builtin_bswap16 (ehdr->e_shentsize);
		ehdr->e_shnum		= __builtin_bswap16 (ehdr->e_shnum);
		ehdr->e_shstrndx	= __builtin_bswap16 (ehdr->e_shstrndx);
	}
}

void
print_elf32_header (Elf32_Ehdr * ehdr)
{
	switch (ehdr->e_type)
	{
	case ET_NONE:
		printf ("e_type\t" macro_to_string (ET_NONE) "\n");
		break;
	case ET_REL:
		printf ("e_type\t" macro_to_string (ET_REL) "\n");
		break;
	case ET_EXEC:
		printf ("e_type\t" macro_to_string (ET_EXEC) "\n");
		break;
	case ET_DYN:
		printf ("e_type\t" macro_to_string (ET_DYN) "\n");
		break;
	case ET_CORE:
		printf ("e_type\t" macro_to_string (ET_CORE) "\n");
		break;
	case ET_LOOS:
		printf ("e_type\t" macro_to_string (ET_LOOS) "\n");
		break;
	case ET_HIOS:
		printf ("e_type\t" macro_to_string (ET_HIOS) "\n");
		break;
	case ET_LOPROC:
		printf ("e_type\t" macro_to_string (ET_LOPROC) "\n");
		break;
	case ET_HIPROC:
		printf ("e_type\t" macro_to_string (ET_HIPROC) "\n");
		break;
	}
	switch (ehdr->e_machine)
	{
	case EM_NONE:
		printf ("e_machine\t" macro_to_string (EM_NONE) "\n");
		break;
	case ET_REL:
		printf ("e_type\t" macro_to_string (ET_REL) "\n");
		break;
	case ET_EXEC:
		printf ("e_type\t" macro_to_string (ET_EXEC) "\n");
		break;
	case ET_DYN:
		printf ("e_type\t" macro_to_string (ET_DYN) "\n");
		break;
	case ET_CORE:
		printf ("e_type\t" macro_to_string (ET_CORE) "\n");
		break;
	case ET_LOOS:
		printf ("e_type\t" macro_to_string (ET_LOOS) "\n");
		break;
	case ET_HIOS:
		printf ("e_type\t" macro_to_string (ET_HIOS) "\n");
		break;
	case ET_LOPROC:
		printf ("e_type\t" macro_to_string (ET_LOPROC) "\n");
		break;
	case ET_HIPROC:
		printf ("e_type\t" macro_to_string (ET_HIPROC) "\n");
		break;
	}
}

int
main ()
{
	FILE * elf_file = fopen ("test.so", "r");
	if (is_elf (elf_file))
	{
		return 0;
	}

	host_class = host_is_little_endian ();
	ei_class = get_ei_class (elf_file);
	ei_data = get_ei_data (elf_file);

	Elf32_Ehdr * elf32_ehdr;
	Elf64_Ehdr * elf64_ehdr;
	switch (ei_class)
	{
	case ELFCLASS32:
		elf32_ehdr = malloc (sizeof (Elf32_Ehdr));
		get_elf32_header (elf_file, elf32_ehdr);
		break;
	case ELFCLASS64:
		elf64_ehdr = malloc (sizeof (Elf64_Ehdr));
		get_elf64_header (elf_file, elf64_ehdr);

		printf ("e_machine\t\t%d\n", elf64_ehdr->e_machine);
		printf ("e_shoff\t\t%lx\n", elf64_ehdr->e_shoff);
		break;
	}

	return 0;
}

