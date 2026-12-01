#include <stdio.h>
#include <inttypes.h>
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "print_elf.h"

FILE * elf_file;
static uint64_t elf_file_size;
uint8_t host_data;
uint8_t ei_class, ei_data;

uint64_t e_entry, e_phoff, e_shoff;
uint16_t e_phentsize, e_phnum, e_shentsize, e_shnum, e_shstrndx;

uint64_t symtab_offset, symtab_entsize;
size_t symtab_num;
uint32_t symtab_link;

Elf64_Ehdr * elf64_ehdr;
Elf64_Shdr ** elf64_shdr_table;
Elf64_Sym ** elf64_symbol_table;

void
get_host_data (void)
{
    uint16_t value = 0x0102;
    const unsigned char *bytes = (const unsigned char *)&value;

	host_data = bytes[0] == 0x02 ? ELFDATA2LSB : ELFDATA2MSB;
}
// 数据读取，包含传入参数的判断
bool
elf_table_fits (uint64_t offset, uint64_t count, uint64_t entry_size)
{
	if (offset > elf_file_size)
		return false;
	if (count == 0)
		return true;
	if (
		entry_size == 0 ||
		count > (elf_file_size - offset) / entry_size
	)
		return false;
	return true;
}
bool
read_elf_data (uint64_t offset, void * buffer, size_t size)
{
	if (
		elf_file == NULL ||
		buffer == NULL ||
		!elf_table_fits (offset, size, 1) ||
		offset > LONG_MAX ||
		fseek (elf_file, (long) offset, SEEK_SET) != 0
	)
		return false;
	return fread (buffer, 1, size, elf_file) == size;
}

int
is_elf (void)
{
	elf_file_size = 0;
	if (
		elf_file == NULL ||
		fseek (elf_file, 0, SEEK_END) != 0
	)
		return 1;
	long size = ftell (elf_file);
	if (size < 0)
		return 1;
	elf_file_size = (uint64_t) size;

	uint8_t e_ident[EI_NIDENT];
	if (
		!read_elf_data (0, e_ident, sizeof (e_ident)) ||
		memcmp (e_ident, "\x7f" "ELF", 4) != 0 ||
		e_ident[EI_VERSION] != EV_CURRENT
	)
		return 1;
	return 0;
}

bool
set_symbol_table (uint64_t offset, uint64_t size, uint64_t entry_size, uint32_t link, size_t symbol_size, size_t pointer_size)
{
	if (
		symtab_entsize != 0 ||
		entry_size == 0 ||
		entry_size < symbol_size ||
		size % entry_size != 0 ||
		link >= e_shnum ||
		!elf_table_fits (offset, size, 1)
	)
		return false;
	uint64_t count = size / entry_size;
	if (
		pointer_size == 0 ||
		count > SIZE_MAX / pointer_size
	)
		return false;

	symtab_offset = offset;
	symtab_entsize = entry_size;
	symtab_num = (size_t) count;
	symtab_link = link;
	return true;
}

void
reset_symbol_table (void)
{
	symtab_offset = 0;
	symtab_entsize = 0;
	symtab_num = 0;
	symtab_link = 0;
}

void
get_ei_class (void)
{
	if (!read_elf_data (EI_CLASS, & ei_class, sizeof (ei_class)))
		ei_class = ELFCLASSNONE;
}

void
get_ei_data (void)
{
	if (!read_elf_data (EI_DATA, & ei_data, sizeof (ei_data)))
		ei_data = ELFDATANONE;
}

void
print_e_ident (void)
{
	static const char * const class_names[] = {
		macro_name (ELFCLASSNONE),
		macro_name (ELFCLASS32),
		macro_name (ELFCLASS64),
	};
	static const char * const data_names[] = {
		macro_name (ELFDATANONE),
		macro_name (ELFDATA2LSB),
		macro_name (ELFDATA2MSB),
	};

	uint8_t e_ident[EI_NIDENT];
	if (!read_elf_data (0, e_ident, sizeof (e_ident)))
		return;

	uint8_t elf_class = e_ident[EI_CLASS];
	uint8_t elf_data = e_ident[EI_DATA];
	if (
		elf_class < sizeof (class_names) / sizeof (class_names[0]) &&
		class_names[elf_class] != NULL
	)
		printf ("EI_CLASS\t%s\n", class_names[elf_class]);
	if (
		elf_data < sizeof (data_names) / sizeof (data_names[0]) &&
		data_names[elf_data] != NULL
	)
		printf ("EI_DATA\t%s\n", data_names[elf_data]);
	printf ("EI_OSABI\t%" PRIu8 "\n", e_ident[EI_OSABI]);
	printf ("EI_ABIVERSION\t%" PRIu8 "\n", e_ident[EI_ABIVERSION]);
}

bool
get_elf64_header (void)
{
	if (!read_elf_data (0, elf64_ehdr, sizeof (Elf64_Ehdr)))
		return false;
	if (host_data != ei_data)
	{
		elf64_ehdr->e_type = __builtin_bswap16 (elf64_ehdr->e_type);
		elf64_ehdr->e_machine = __builtin_bswap16 (elf64_ehdr->e_machine);
		elf64_ehdr->e_version = __builtin_bswap32 (elf64_ehdr->e_version);
		elf64_ehdr->e_entry = __builtin_bswap64 (elf64_ehdr->e_entry);
		elf64_ehdr->e_phoff = __builtin_bswap64 (elf64_ehdr->e_phoff);
		elf64_ehdr->e_shoff = __builtin_bswap64 (elf64_ehdr->e_shoff);
		elf64_ehdr->e_flags = __builtin_bswap32 (elf64_ehdr->e_flags);
		elf64_ehdr->e_ehsize = __builtin_bswap16 (elf64_ehdr->e_ehsize);
		elf64_ehdr->e_phentsize = __builtin_bswap16 (elf64_ehdr->e_phentsize);
		elf64_ehdr->e_phnum = __builtin_bswap16 (elf64_ehdr->e_phnum);
		elf64_ehdr->e_shentsize = __builtin_bswap16 (elf64_ehdr->e_shentsize);
		elf64_ehdr->e_shnum = __builtin_bswap16 (elf64_ehdr->e_shnum);
		elf64_ehdr->e_shstrndx = __builtin_bswap16 (elf64_ehdr->e_shstrndx);
	}
	if (
		elf64_ehdr->e_version != EV_CURRENT ||
		elf64_ehdr->e_ehsize < sizeof (Elf64_Ehdr) ||
		!elf_table_fits (0, elf64_ehdr->e_ehsize, 1)
	)
		return false;

	e_entry		= elf64_ehdr->e_entry;
	e_phoff		= elf64_ehdr->e_phoff;
	e_shoff		= elf64_ehdr->e_shoff;
	e_phentsize	= elf64_ehdr->e_phentsize;
	e_phnum		= elf64_ehdr->e_phnum;
	e_shentsize	= elf64_ehdr->e_shentsize;
	e_shnum		= elf64_ehdr->e_shnum;
	e_shstrndx	= elf64_ehdr->e_shstrndx;
	return true;
}

void
print_elf64_header (void)
{
	if (elf64_ehdr == NULL)
		return;

	char buffer[sizeof ("0x0000000000000000")];

	snprintf (buffer, sizeof (buffer), "0x%08" PRIx64, elf64_ehdr->e_entry);
	printf ("%-16s" "%-16s\n", "e_entry", buffer);

	snprintf (buffer, sizeof (buffer), "0x%08" PRIx64, elf64_ehdr->e_phoff);
	printf ("%-16s%-16s\n", "e_phoff", buffer);

	snprintf (buffer, sizeof (buffer), "0x%08" PRIx64, elf64_ehdr->e_shoff);
	printf ("%-16s%-16s\n", "e_shoff", buffer);

	snprintf (buffer, sizeof (buffer), "0x%08" PRIx32, elf64_ehdr->e_flags);
	printf ("%-16s%-16s\n", "e_flags", buffer);

	snprintf (buffer, sizeof (buffer), "0x%08" PRIx32, elf64_ehdr->e_flags);
	printf ("%-16s%-16s\n", "e_flags", buffer);

	printf ("%-16s%-16" PRIu16 "\n", "e_phentsize", elf64_ehdr->e_phentsize);
	printf ("%-16s%-16" PRIu16 "\n", "e_phnum", elf64_ehdr->e_phnum);
	printf ("%-16s%-16" PRIu16 "\n", "e_shentsize", elf64_ehdr->e_shentsize);
	printf ("%-16s%-16" PRIu16 "\n", "e_shnum", elf64_ehdr->e_shnum);
	printf ("%-16s%-16" PRIu16 "\n", "e_shstrndx", elf64_ehdr->e_shstrndx);
}

static bool
elf64_string_table_fits (uint32_t index)
{
	if (index >= e_shnum)
		return false;

	const Elf64_Shdr * shdr = elf64_shdr_table[index];
	if (
		shdr == NULL ||
		shdr->sh_type != SHT_STRTAB
	)
		return false;

	return elf_table_fits (shdr->sh_offset, shdr->sh_size, 1);
}

bool
get_elf64_section_header_table (void)
{
	reset_symbol_table ();
	if (e_shnum == 0)
	{
		if (
			e_shoff != 0 ||
			e_shstrndx != SHN_UNDEF
		)
			return false;
		return true;
	}
	if (
		elf64_shdr_table == NULL ||
		e_shoff == 0 ||
		e_shentsize < sizeof (Elf64_Shdr) ||
		!elf_table_fits (e_shoff, e_shnum, e_shentsize)
	)
		return false;

	size_t sections_read = 0;
	for (; sections_read < e_shnum; sections_read++)
	{
		uint64_t offset = e_shoff + (uint64_t) sections_read * e_shentsize;
		Elf64_Shdr * shdr = malloc (sizeof (Elf64_Shdr));
		if (
			shdr == NULL ||
			!read_elf_data (offset, shdr, sizeof (Elf64_Shdr))
		)
		{
			free (shdr);
			goto cleanup_sections;
		}
		if (host_data != ei_data)
		{
			shdr->sh_name = __builtin_bswap32 (shdr->sh_name);
			shdr->sh_type = __builtin_bswap32 (shdr->sh_type);
			shdr->sh_flags = __builtin_bswap64 (shdr->sh_flags);
			shdr->sh_addr = __builtin_bswap64 (shdr->sh_addr);
			shdr->sh_offset = __builtin_bswap64 (shdr->sh_offset);
			shdr->sh_size = __builtin_bswap64 (shdr->sh_size);
			shdr->sh_link = __builtin_bswap32 (shdr->sh_link);
			shdr->sh_info = __builtin_bswap32 (shdr->sh_info);
			shdr->sh_addralign = __builtin_bswap64 (shdr->sh_addralign);
			shdr->sh_entsize = __builtin_bswap64 (shdr->sh_entsize);
		}
		elf64_shdr_table[sections_read] = shdr;
	}

	if (
		e_shstrndx != SHN_UNDEF &&
		!elf64_string_table_fits (e_shstrndx)
	)
		goto cleanup_sections;

	for (size_t i = 0; i < e_shnum; i++)
	{
		const Elf64_Shdr * shdr = elf64_shdr_table[i];
		if (shdr->sh_type != SHT_SYMTAB)
			continue;

		if (
			!elf64_string_table_fits (shdr->sh_link) ||
			!set_symbol_table (shdr->sh_offset, shdr->sh_size, shdr->sh_entsize,
			                   shdr->sh_link, sizeof (Elf64_Sym), sizeof (Elf64_Sym *))
		)
			goto cleanup_sections;
	}
	return true;

	cleanup_sections:
	for (size_t i = 0; i < sections_read; i++)
	{
		free (elf64_shdr_table[i]);
		elf64_shdr_table[i] = NULL;
	}
	reset_symbol_table ();
	return false;
}

void
print_sh_type (uint32_t sh_type)
{
	static const char * const sh_type_names[] = {
		macro_name (SHT_NULL),
		macro_name (SHT_PROGBITS),
		macro_name (SHT_SYMTAB),
		macro_name (SHT_STRTAB),
		macro_name (SHT_RELA),
		macro_name (SHT_HASH),
		macro_name (SHT_DYNAMIC),
		macro_name (SHT_NOTE),
		macro_name (SHT_NOBITS),
		macro_name (SHT_REL),
		macro_name (SHT_SHLIB),
		macro_name (SHT_DYNSYM),
		macro_name (SHT_INIT_ARRAY),
		macro_name (SHT_FINI_ARRAY),
		macro_name (SHT_PREINIT_ARRAY),
		macro_name (SHT_GROUP),
		macro_name (SHT_SYMTAB_SHNDX),
		macro_name (SHT_RELR),
	};

	const char * name;
	if (
		sh_type < sizeof (sh_type_names) / sizeof (sh_type_names[0]) &&
		sh_type_names[sh_type] != NULL
	)
	{
		name = sh_type_names[sh_type];
	}
	else
	{
		switch (sh_type)
		{
		case SHT_LOOS:
			name = "SHT_LOOS";
			break;
		case SHT_HIOS:
			name = "SHT_HIOS";
			break;
		case SHT_LOPROC:
			name = "SHT_LOPROC";
			break;
		case SHT_HIPROC:
			name = "SHT_HIPROC";
			break;
		case SHT_LOUSER:
			name = "SHT_LOUSER";
			break;
		case SHT_HIUSER:
			name = "SHT_HIUSER";
			break;
		default:
			name = NULL;
			break;
		}
	}

	if (name != NULL)
		printf ("%-16s", name);
	else
	{
		char buffer[sizeof ("0x00000000")];
		snprintf (buffer, sizeof (buffer), "0x%08" PRIx32, sh_type);
		printf ("%-16s", buffer);
	}
}

char *
read_string_table (uint64_t offset, uint64_t size)
{
	if (
		size == 0 ||
		size > SIZE_MAX ||
		!elf_table_fits (offset, size, 1)
	)
		return NULL;

	char * string_table = malloc ((size_t) size);
	if (
		string_table == NULL ||
		!read_elf_data (offset, string_table, (size_t) size)
	)
	{
		free (string_table);
		return NULL;
	}
	return string_table;
}

void
print_elf64_section_header_table (void)
{
	if (
		elf64_shdr_table == NULL &&
		e_shnum != 0
	)
		return;

	const Elf64_Shdr * shstr_header = NULL;
	char * shstr = NULL;

	if (
		e_shstrndx != SHN_UNDEF &&
		elf64_string_table_fits (e_shstrndx)
	)
		shstr_header = elf64_shdr_table[e_shstrndx];

	if (shstr_header != NULL)
		shstr = read_string_table (shstr_header->sh_offset, shstr_header->sh_size);

	printf ("%-8s%-24s%-16s%-16s%-16s%-16s%-16s%-8s%-8s%-16s%-8s\n", "index", "sh_name", "sh_type", "sh_flags", "sh_addr", "sh_offset", "sh_size", "sh_link", "sh_info", "sh_addralign", "sh_entsize");

	char buffer[sizeof ("0x0000000000000000")];
	for (size_t i = 0; i < e_shnum; i++)
	{
		const Elf64_Shdr * shdr = elf64_shdr_table[i];
		if (shdr == NULL)
			continue;

		const char * name = "";
		if (
			shstr != NULL &&
			shdr->sh_name < shstr_header->sh_size &&
			memchr (&shstr[shdr->sh_name], '\0', (size_t) (shstr_header->sh_size - shdr->sh_name)) != NULL
		)
		{
			name = &shstr[shdr->sh_name];
		}

		printf ("%-8zu%-24s", i, name);
		print_sh_type (shdr->sh_type);

		snprintf (buffer, sizeof (buffer), "0x%08" PRIx64, shdr->sh_flags);
		printf ("%-15s ", buffer);
		snprintf (buffer, sizeof (buffer), "0x%08" PRIx64, shdr->sh_addr);
		printf ("%-15s ", buffer);
		snprintf (buffer, sizeof (buffer), "0x%08" PRIx64, shdr->sh_offset);
		printf ("%-15s ", buffer);
		snprintf (buffer, sizeof (buffer), "0x%08" PRIx64, shdr->sh_size);
		printf ("%-15s ", buffer);

		printf ("%-7" PRIu32 " %-7" PRIu32 " %-15" PRIu64 " %-8" PRIu64 "\n",
		        shdr->sh_link, shdr->sh_info, shdr->sh_addralign, shdr->sh_entsize);
	}
	free (shstr);
}

bool
get_elf64_symbol_table (void)
{
	if (symtab_num == 0)
		return true;

	if (
		elf64_symbol_table == NULL ||
		symtab_entsize < sizeof (Elf64_Sym) ||
		!elf_table_fits (symtab_offset, symtab_num, symtab_entsize)
	)
		return false;

	size_t i;
	for (i = 0; i < symtab_num; i++)
	{
		uint64_t offset = symtab_offset + (uint64_t) i * symtab_entsize;
		Elf64_Sym * sym = malloc (sizeof (Elf64_Sym));
		if (
			sym == NULL ||
			!read_elf_data (offset, sym, sizeof (Elf64_Sym))
		)
		{
			free (sym);
			break;
		}

		if (host_data != ei_data)
		{
			sym->st_name = __builtin_bswap32 (sym->st_name);
			sym->st_shndx = __builtin_bswap16 (sym->st_shndx);
			sym->st_value = __builtin_bswap64 (sym->st_value);
			sym->st_size = __builtin_bswap64 (sym->st_size);
		}
		elf64_symbol_table[i] = sym;
	}

	if (i == symtab_num)
		return true;

	for (size_t j = 0; j < i; j++)
	{
		free (elf64_symbol_table[j]);
		elf64_symbol_table[j] = NULL;
	}
	return false;
}

static void
print_symbol_code (uint8_t code, const char * const names[], size_t name_count)
{
	if (
		code < name_count &&
		names[code] != NULL
	)
	{
		printf ("%-16s", names[code]);
		return;
	}

	char buffer[sizeof ("0xff")];
	snprintf (buffer, sizeof (buffer), "0x%02" PRIx8, code);
	printf ("%-16s", buffer);
}

void
print_st_bind (uint8_t st_bind)
{
	static const char * const st_bind_names[] = {
		macro_name (STB_LOCAL),
		macro_name (STB_GLOBAL),
		macro_name (STB_WEAK),
		macro_name (STB_LOOS),
		macro_name (STB_HIOS),
		macro_name (STB_LOPROC),
		macro_name (STB_HIPROC),
	};
	print_symbol_code (st_bind, st_bind_names, sizeof (st_bind_names) / sizeof (st_bind_names[0]));
}

void
print_st_type (uint8_t st_type)
{
	static const char * const st_type_names[] = {
		macro_name (STT_NOTYPE),
		macro_name (STT_OBJECT),
		macro_name (STT_FUNC),
		macro_name (STT_SECTION),
		macro_name (STT_FILE),
		macro_name (STT_COMMON),
		macro_name (STT_TLS),
		macro_name (STT_LOOS),
		macro_name (STT_HIOS),
		macro_name (STT_LOPROC),
		macro_name (STT_HIPROC),
	};
	print_symbol_code (st_type, st_type_names, sizeof (st_type_names) / sizeof (st_type_names[0]));
}

void
print_st_visibility (uint8_t st_visibility)
{
	static const char * const st_visibility_names[] = {
		macro_name (STV_DEFAULT),
		macro_name (STV_INTERNAL),
		macro_name (STV_HIDDEN),
		macro_name (STV_PROTECTED),
		macro_name (STV_EXPORTED),
		macro_name (STV_SINGLETON),
		macro_name (STV_ELIMINATE),
	};
	print_symbol_code (st_visibility, st_visibility_names,
	                   sizeof (st_visibility_names) / sizeof (st_visibility_names[0]));
}

void
print_st_shndx (uint16_t st_shndx)
{
	const char * name;
	switch (st_shndx)
	{
	case SHN_UNDEF:
		name = "SHN_UNDEF";
		break;
	case SHN_ABS:
		name = "SHN_ABS";
		break;
	case SHN_COMMON:
		name = "SHN_COMMON";
		break;
	case SHN_XINDEX:
		name = "SHN_XINDEX";
		break;
	default:
		name = NULL;
		break;
	}

	if (name != NULL)
		printf ("%-16s", name);
	else if (st_shndx < SHN_LORESERVE)
		printf ("%-16" PRIu16, st_shndx);
	else
	{
		char buffer[sizeof ("0xffff")];
		snprintf (buffer, sizeof (buffer), "0x%04" PRIx16, st_shndx);
		printf ("%-16s", buffer);
	}
}

void
print_elf64_symbol_table (void)
{
	if (
		elf64_shdr_table == NULL &&
		e_shnum != 0
	)
		return;

	const Elf64_Shdr * str_header = NULL;
	char * str = NULL;

	if (
		symtab_link != SHN_UNDEF &&
		elf64_string_table_fits (symtab_link)
	)
		str_header = elf64_shdr_table[symtab_link];

	if (str_header != NULL)
		str = read_string_table (str_header->sh_offset, str_header->sh_size);

	printf ("%-8s%-48s%-16s%-16s%-16s%-16s%-16s%-16s\n", "index", "st_name", "st_bind", "st_type", "st_visibility", "st_shndx", "st_value", "st_size");

	char buffer[sizeof ("0x0000000000000000")];
	for (size_t i = 0; i < symtab_num; i++)
	{
		const Elf64_Sym * sym = elf64_symbol_table[i];
		if (sym == NULL)
			continue;

		const char * name = "";
		if (
			str != NULL &&
			sym->st_name < str_header->sh_size &&
			memchr (&str[sym->st_name], '\0', (size_t) (str_header->sh_size - sym->st_name)) != NULL
		)
		{
			name = &str[sym->st_name];
		}

		printf ("%-8zu%-48s", i, name);
		print_st_bind (ELF64_ST_BIND (sym->st_info));
		print_st_type (ELF64_ST_TYPE (sym->st_info));
		print_st_visibility (ELF64_ST_VISIBILITY (sym->st_other));
		print_st_shndx (sym->st_shndx);
		
		snprintf (buffer, sizeof (buffer), "0x%08" PRIx64, sym->st_value);
		printf ("%-15s ", buffer);
		snprintf (buffer, sizeof (buffer), "0x%08" PRIx64, sym->st_size);
		printf ("%-15s ", buffer);

		printf ("\n");
	}

	free (str);
}

int
main (void)
{
	elf_file = fopen ("test.so", "rb");
	if (elf_file == NULL)
	{
		perror ("test.so");
		return EXIT_FAILURE;
	}

	int result = EXIT_FAILURE;
	bool sections_read = false;
	if (is_elf () != 0)
		goto cleanup;
	
	get_host_data ();
	get_ei_class ();
	get_ei_data ();

	if (
		ei_data != ELFDATA2LSB &&
		ei_data != ELFDATA2MSB
	)
		goto cleanup;

	switch (ei_class)
	{
	case ELFCLASS32:
		elf32_ehdr = malloc (sizeof (Elf32_Ehdr));
		if (
			elf32_ehdr == NULL ||
			!get_elf32_header ()
		)
			break;
		if (e_shnum != 0)
			elf32_shdr_table = calloc (e_shnum, sizeof (Elf32_Shdr *));
		sections_read = get_elf32_section_header_table ();
		if (!sections_read)
			break;
		if (symtab_num != 0)
			elf32_symbol_table = calloc (symtab_num, sizeof (Elf32_Sym *));
		if (get_elf32_symbol_table ())
			result = EXIT_SUCCESS;
		break;
	case ELFCLASS64:
		elf64_ehdr = malloc (sizeof (Elf64_Ehdr));
		if (
			elf64_ehdr == NULL ||
			!get_elf64_header ()
		)
			break;
		if (e_shnum != 0)
			elf64_shdr_table = calloc (e_shnum, sizeof (Elf64_Shdr *));
		sections_read = get_elf64_section_header_table ();
		if (!sections_read)
			break;
		if (symtab_num != 0)
			elf64_symbol_table = calloc (symtab_num, sizeof (Elf64_Sym *));
		if (get_elf64_symbol_table ())
		{
			result = EXIT_SUCCESS;
		}
		print_elf64_section_header_table ();
		printf ("\n");
		print_elf64_symbol_table ();
		break;
	}

cleanup:
	if (sections_read)
	{
		for (size_t i = 0; i < e_shnum; i++)
		{
			if (ei_class == ELFCLASS32)
				free (elf32_shdr_table[i]);
			else
				free (elf64_shdr_table[i]);
		}
	}
	if (result == EXIT_SUCCESS)
	{
		for (size_t i = 0; i < symtab_num; i++)
		{
			if (ei_class == ELFCLASS32)
				free (elf32_symbol_table[i]);
			else
				free (elf64_symbol_table[i]);
		}
	}
	free (elf32_ehdr);
	free (elf64_ehdr);
	free (elf32_shdr_table);
	free (elf64_shdr_table);
	free (elf32_symbol_table);
	free (elf64_symbol_table);

	if (result != EXIT_SUCCESS)
		fprintf (stderr, "Could not parse test.so as an ELF file\n");
	if (fclose (elf_file) != 0)
	{
		perror ("test.so");
		return EXIT_FAILURE;
	}
	return result;
}
