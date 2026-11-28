#include <stdio.h>
#include <inttypes.h>
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "print_elf.h"

uint8_t host_data;
uint8_t ei_class, ei_data;
uint64_t e_entry, e_phoff, e_shoff;
uint16_t e_phentsize, e_phnum, e_shentsize, e_shnum, e_shstrndx;

uint8_t
host_is_little_endian (void)
{
    uint16_t value = 0x0102;
    const unsigned char *bytes = (const unsigned char *)&value;
    return bytes[0] == 0x02;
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

uint8_t
get_ei_class (FILE * elf_file)
{
	char * e_ident = malloc (EI_NIDENT * sizeof (char));
	fseek (elf_file, 0, SEEK_SET);
	fread (e_ident, 1, EI_NIDENT, elf_file);
	int ei_class = e_ident[EI_CLASS];
	free (e_ident);
	return ei_class;
}

uint8_t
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

	char e_ident[EI_NIDENT];
	if (fseek (elf_file, 0, SEEK_SET) != 0
	    || fread (e_ident, 1, sizeof (e_ident), elf_file) != sizeof (e_ident))
		return;

	uint8_t elf_class = (uint8_t) e_ident[EI_CLASS];
	uint8_t elf_data = (uint8_t) e_ident[EI_DATA];
	if (elf_class < sizeof (class_names) / sizeof (class_names[0])
	    && class_names[elf_class] != NULL)
		printf ("EI_CLASS\t%s\n", class_names[elf_class]);
	if (elf_data < sizeof (data_names) / sizeof (data_names[0])
	    && data_names[elf_data] != NULL)
		printf ("EI_DATA\t%s\n", data_names[elf_data]);
	printf ("EI_OSABI\t%d\n", e_ident[EI_OSABI]);
	printf ("EI_ABIVERSION\t%d\n", e_ident[EI_ABIVERSION]);
}

void
get_elf32_header (FILE * elf_file, Elf32_Ehdr * ehdr)
{
	fseek (elf_file, 0, SEEK_SET);
	fread (ehdr, 1, sizeof (Elf32_Ehdr), elf_file);
	if (host_data != ei_data)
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
	e_entry		= ehdr->e_entry;
	e_phoff		= ehdr->e_phoff;
	e_shoff		= ehdr->e_shoff;
	e_phentsize	= ehdr->e_phentsize;
	e_phnum		= ehdr->e_phnum;
	e_shentsize	= ehdr->e_shentsize;
	e_shnum		= ehdr->e_shnum;
	e_shstrndx	= ehdr->e_shstrndx;
}

void
get_elf64_header (FILE * elf_file, Elf64_Ehdr * ehdr)
{
	fseek (elf_file, 0, SEEK_SET);
	fread (ehdr, 1, sizeof (Elf64_Ehdr), elf_file);
	if (host_data != ei_data)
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
	e_entry		= ehdr->e_entry;
	e_phoff		= ehdr->e_phoff;
	e_shoff		= ehdr->e_shoff;
	e_phentsize	= ehdr->e_phentsize;
	e_phnum		= ehdr->e_phnum;
	e_shentsize	= ehdr->e_shentsize;
	e_shnum		= ehdr->e_shnum;
	e_shstrndx	= ehdr->e_shstrndx;
}

static void
print_e_type (uint16_t e_type)
{
	static const char * const e_type_names[] = {
		macro_name (ET_NONE),
		macro_name (ET_REL),
		macro_name (ET_EXEC),
		macro_name (ET_DYN),
		macro_name (ET_CORE),
	};

	const char * name;
	if (e_type < sizeof (e_type_names) / sizeof (e_type_names[0])
	    && e_type_names[e_type] != NULL)
	{
		name = e_type_names[e_type];
	}
	else
	{
		switch (e_type)
		{
		case ET_LOOS:
			name = "ET_LOOS";
			break;
		case ET_HIOS:
			name = "ET_HIOS";
			break;
		case ET_LOPROC:
			name = "ET_LOPROC";
			break;
		case ET_HIPROC:
			name = "ET_HIPROC";
			break;
		default:
			name = NULL;
			break;
		}
	}

	if (name != NULL)
		printf ("%-16s%-16s\n", "e_type", name);
	else
	{
		char * buffer = malloc (16 * sizeof (char));
		sprintf (buffer, "0x%08x", e_type);
		printf ("%-16s%-16s\n", "e_type", buffer);
		free (buffer);
	}
}

static void
print_e_machine (uint16_t e_machine)
{
	static const char * const e_machine_names[] = {
		macro_name (EM_NONE),
		macro_name (EM_M32),
		macro_name (EM_SPARC),
		macro_name (EM_386),
		macro_name (EM_68K),
		macro_name (EM_88K),
		macro_name (EM_IAMCU),
		macro_name (EM_860),
		macro_name (EM_MIPS),
		macro_name (EM_S370),
		macro_name (EM_MIPS_RS3_LE),
		macro_name (EM_PARISC),
		macro_name (EM_VPP500),
		macro_name (EM_SPARC32PLUS),
		macro_name (EM_960),
		macro_name (EM_PPC),
		macro_name (EM_PPC64),
		macro_name (EM_S390),
		macro_name (EM_SPU),
		macro_name (EM_V800),
		macro_name (EM_FR20),
		macro_name (EM_RH32),
		macro_name (EM_RCE),
		macro_name (EM_ARM),
		macro_name (EM_ALPHA),
		macro_name (EM_SH),
		macro_name (EM_SPARCV9),
		macro_name (EM_TRICORE),
		macro_name (EM_ARC),
		macro_name (EM_H8_300),
		macro_name (EM_H8_300H),
		macro_name (EM_H8S),
		macro_name (EM_H8_500),
		macro_name (EM_IA_64),
		macro_name (EM_MIPS_X),
		macro_name (EM_COLDFIRE),
		macro_name (EM_68HC12),
		macro_name (EM_MMA),
		macro_name (EM_PCP),
		macro_name (EM_NCPU),
		macro_name (EM_NDR1),
		macro_name (EM_STARCORE),
		macro_name (EM_ME16),
		macro_name (EM_ST100),
		macro_name (EM_TINYJ),
		macro_name (EM_X86_64),
		macro_name (EM_PDSP),
		macro_name (EM_PDP10),
		macro_name (EM_PDP11),
		macro_name (EM_FX66),
		macro_name (EM_ST9PLUS),
		macro_name (EM_ST7),
		macro_name (EM_68HC16),
		macro_name (EM_68HC11),
		macro_name (EM_68HC08),
		macro_name (EM_68HC05),
		macro_name (EM_SVX),
		macro_name (EM_ST19),
		macro_name (EM_VAX),
		macro_name (EM_CRIS),
		macro_name (EM_JAVELIN),
		macro_name (EM_FIREPATH),
		macro_name (EM_ZSP),
		macro_name (EM_MMIX),
		macro_name (EM_HUANY),
		macro_name (EM_PRISM),
		macro_name (EM_AVR),
		macro_name (EM_FR30),
		macro_name (EM_D10V),
		macro_name (EM_D30V),
		macro_name (EM_V850),
		macro_name (EM_M32R),
		macro_name (EM_MN10300),
		macro_name (EM_MN10200),
		macro_name (EM_PJ),
		macro_name (EM_OPENRISC),
		macro_name (EM_ARC_COMPACT),
		macro_name (EM_XTENSA),
		macro_name (EM_VIDEOCORE),
		macro_name (EM_TMM_GPP),
		macro_name (EM_NS32K),
		macro_name (EM_TPC),
		macro_name (EM_SNP1K),
		macro_name (EM_ST200),
		macro_name (EM_IP2K),
		macro_name (EM_MAX),
		macro_name (EM_CR),
		macro_name (EM_F2MC16),
		macro_name (EM_MSP430),
		macro_name (EM_BLACKFIN),
		macro_name (EM_SE_C33),
		macro_name (EM_SEP),
		macro_name (EM_ARCA),
		macro_name (EM_UNICORE),
		macro_name (EM_EXCESS),
		macro_name (EM_DXP),
		macro_name (EM_ALTERA_NIOS2),
		macro_name (EM_CRX),
		macro_name (EM_XGATE),
		macro_name (EM_C166),
		macro_name (EM_M16C),
		macro_name (EM_DSPIC30F),
		macro_name (EM_CE),
		macro_name (EM_M32C),
		macro_name (EM_TSK3000),
		macro_name (EM_RS08),
		macro_name (EM_SHARC),
		macro_name (EM_ECOG2),
		macro_name (EM_SCORE7),
		macro_name (EM_DSP24),
		macro_name (EM_VIDEOCORE3),
		macro_name (EM_LATTICEMICO32),
		macro_name (EM_SE_C17),
		macro_name (EM_TI_C6000),
		macro_name (EM_TI_C2000),
		macro_name (EM_TI_C5500),
		macro_name (EM_TI_ARP32),
		macro_name (EM_TI_PRU),
		macro_name (EM_MMDSP_PLUS),
		macro_name (EM_CYPRESS_M8C),
		macro_name (EM_R32C),
		macro_name (EM_TRIMEDIA),
		macro_name (EM_QDSP6),
		macro_name (EM_8051),
		macro_name (EM_STXP7X),
		macro_name (EM_NDS32),
		/* EM_ECOG1 is an alias for EM_ECOG1X. */
		macro_name (EM_ECOG1X),
		macro_name (EM_MAXQ30),
		macro_name (EM_XIMO16),
		macro_name (EM_MANIK),
		macro_name (EM_CRAYNV2),
		macro_name (EM_RX),
		macro_name (EM_METAG),
		macro_name (EM_MCST_ELBRUS),
		macro_name (EM_ECOG16),
		macro_name (EM_CR16),
		macro_name (EM_ETPU),
		macro_name (EM_SLE9X),
		macro_name (EM_L10M),
		macro_name (EM_K10M),
		macro_name (EM_AARCH64),
		macro_name (EM_AVR32),
		macro_name (EM_STM8),
		macro_name (EM_TILE64),
		macro_name (EM_TILEPRO),
		macro_name (EM_MICROBLAZE),
		macro_name (EM_CUDA),
		macro_name (EM_TILEGX),
		macro_name (EM_CLOUDSHIELD),
		macro_name (EM_COREA_1ST),
		macro_name (EM_COREA_2ND),
		macro_name (EM_ARC_COMPACT2),
		macro_name (EM_OPEN8),
		macro_name (EM_RL78),
		macro_name (EM_VIDEOCORE5),
		macro_name (EM_78KOR),
		macro_name (EM_56800EX),
		macro_name (EM_BA1),
		macro_name (EM_BA2),
		macro_name (EM_XCORE),
		macro_name (EM_MCHP_PIC),
		macro_name (EM_INTELGT),
		macro_name (EM_INTEL206),
		macro_name (EM_INTEL207),
		macro_name (EM_INTEL208),
		macro_name (EM_INTEL209),
		macro_name (EM_KM32),
		macro_name (EM_KMX32),
		macro_name (EM_KMX16),
		macro_name (EM_KMX8),
		macro_name (EM_KVARC),
		macro_name (EM_CDP),
		macro_name (EM_COGE),
		macro_name (EM_COOL),
		macro_name (EM_NORC),
		macro_name (EM_CSR_KALIMBA),
		macro_name (EM_Z80),
		macro_name (EM_VISIUM),
		macro_name (EM_FT32),
		macro_name (EM_MOXIE),
		macro_name (EM_AMDGPU),
		macro_name (EM_RISCV),
		macro_name (EM_LANAI),
		macro_name (EM_CEVA),
		macro_name (EM_CEVA_X2),
		macro_name (EM_BPF),
		macro_name (EM_GRAPHCORE_IPU),
		macro_name (EM_IMG1),
		macro_name (EM_NFP),
		macro_name (EM_VE),
		macro_name (EM_CSKY),
		macro_name (EM_ARC_COMPACT3_64),
		macro_name (EM_MCS6502),
		macro_name (EM_ARC_COMPACT3),
		macro_name (EM_KVX),
		macro_name (EM_65816),
		macro_name (EM_LOONGARCH),
		macro_name (EM_KF32),
		macro_name (EM_U16_U8CORE),
		macro_name (EM_TACHYUM),
		macro_name (EM_56800EF),
		macro_name (EM_SBF),
		macro_name (EM_AIENGINE),
		macro_name (EM_SIMA_MLA),
		macro_name (EM_BANG),
		macro_name (EM_LOONGGPU),
		macro_name (EM_SW64),
		macro_name (EM_AIECTRLCODE),
		macro_name (EM_PPU),
		macro_name (EM_LST),
		macro_name (EM_CHILI),
	};

	if (e_machine < sizeof (e_machine_names) / sizeof (e_machine_names[0])
	    && e_machine_names[e_machine] != NULL)
		printf ("%-16s%-16s\n", "e_machine", e_machine_names[e_machine]);
	else
	{
		char * buffer = malloc (16 * sizeof (char));
		sprintf (buffer, "0x%08x", e_machine);
		printf ("%-16s%-16s\n", "e_machine", buffer);
		free (buffer);
	}
}

void
print_elf32_header (Elf32_Ehdr * ehdr)
{
	char * buffer = malloc (16 * sizeof (char));

	print_e_type (ehdr->e_type);
	print_e_machine (ehdr->e_machine);

	sprintf (buffer, "0x%08x", ehdr->e_entry);
	printf ("%-16s" "%-16s\n", "e_entry", buffer);

	sprintf (buffer, "0x%08x", ehdr->e_phoff);
	printf ("%-16s%-16s\n", "e_phoff", buffer);

	sprintf (buffer, "0x%08x", ehdr->e_shoff);
	printf ("%-16s%-16s\n", "e_shoff", buffer);

	sprintf (buffer, "0x%08x", ehdr->e_flags);
	printf ("%-16s%-16s\n", "e_flags", buffer);

	sprintf (buffer, "0x%08x", ehdr->e_flags);
	printf ("%-16s%-16s\n", "e_flags", buffer);

	printf ("%-16s%-16d\n", "e_phentsize", ehdr->e_phentsize);
	printf ("%-16s%-16d\n", "e_phnum", ehdr->e_phnum);
	printf ("%-16s%-16d\n", "e_shentsize", ehdr->e_shentsize);
	printf ("%-16s%-16d\n", "e_shnum", ehdr->e_shnum);
	printf ("%-16s%-16d\n", "e_shstrndx", ehdr->e_shstrndx);
}

void
print_elf64_header (Elf64_Ehdr * ehdr)
{
	char * buffer = malloc (16 * sizeof (char));

	sprintf (buffer, "0x%08x", ehdr->e_entry);
	printf ("%-16s" "%-16s\n", "e_entry", buffer);

	sprintf (buffer, "0x%08x", ehdr->e_phoff);
	printf ("%-16s%-16s\n", "e_phoff", buffer);

	sprintf (buffer, "0x%08x", ehdr->e_shoff);
	printf ("%-16s%-16s\n", "e_shoff", buffer);

	sprintf (buffer, "0x%08x", ehdr->e_flags);
	printf ("%-16s%-16s\n", "e_flags", buffer);

	sprintf (buffer, "0x%08x", ehdr->e_flags);
	printf ("%-16s%-16s\n", "e_flags", buffer);

	printf ("%-16s%-16d\n", "e_phentsize", ehdr->e_phentsize);
	printf ("%-16s%-16d\n", "e_phnum", ehdr->e_phnum);
	printf ("%-16s%-16d\n", "e_shentsize", ehdr->e_shentsize);
	printf ("%-16s%-16d\n", "e_shnum", ehdr->e_shnum);
	printf ("%-16s%-16d\n", "e_shstrndx", ehdr->e_shstrndx);
}

void
get_elf32_section_header_table (FILE * elf_file, Elf32_Shdr ** shdr_table)
{
	for (int i = 0; i < e_shnum; i++)
	{
		shdr_table[i] = malloc (e_shentsize);
		fseek (elf_file, e_shoff + i * e_shentsize, SEEK_SET);
		fread (shdr_table[i], 1, e_shentsize, elf_file);
	}
	if (host_data != ei_data)
	{
		for (int i = 0; i < e_shnum; i++)
		{
			shdr_table[i]->sh_name = __builtin_bswap16 (shdr_table[i]->sh_name);
			shdr_table[i]->sh_type = __builtin_bswap16 (shdr_table[i]->sh_type);
			shdr_table[i]->sh_flags = __builtin_bswap16 (shdr_table[i]->sh_flags);
			shdr_table[i]->sh_addr = __builtin_bswap16 (shdr_table[i]->sh_addr);
			shdr_table[i]->sh_offset = __builtin_bswap16 (shdr_table[i]->sh_offset);
			shdr_table[i]->sh_size = __builtin_bswap16 (shdr_table[i]->sh_size);
			shdr_table[i]->sh_link = __builtin_bswap16 (shdr_table[i]->sh_link);
			shdr_table[i]->sh_info = __builtin_bswap16 (shdr_table[i]->sh_info);
			shdr_table[i]->sh_addralign = __builtin_bswap16 (shdr_table[i]->sh_addralign);
			shdr_table[i]->sh_entsize = __builtin_bswap16 (shdr_table[i]->sh_entsize);
		}
	}
}

void
get_elf64_section_header_table (FILE * elf_file, Elf64_Shdr ** shdr_table)
{
	for (int i = 0; i < e_shnum; i++)
	{
		shdr_table[i] = malloc (e_shentsize);
		fseek (elf_file, e_shoff + i * e_shentsize, SEEK_SET);
		fread (shdr_table[i], 1, e_shentsize, elf_file);
	}
	if (host_data != ei_data)
	{
		for (int i = 0; i < e_shnum; i++)
		{
			shdr_table[i]->sh_name = __builtin_bswap32 (shdr_table[i]->sh_name);
			shdr_table[i]->sh_type = __builtin_bswap32 (shdr_table[i]->sh_type);
			shdr_table[i]->sh_flags = __builtin_bswap64 (shdr_table[i]->sh_flags);
			shdr_table[i]->sh_addr = __builtin_bswap64 (shdr_table[i]->sh_addr);
			shdr_table[i]->sh_offset = __builtin_bswap64 (shdr_table[i]->sh_offset);
			shdr_table[i]->sh_size = __builtin_bswap64 (shdr_table[i]->sh_size);
			shdr_table[i]->sh_link = __builtin_bswap32 (shdr_table[i]->sh_link);
			shdr_table[i]->sh_info = __builtin_bswap32 (shdr_table[i]->sh_info);
			shdr_table[i]->sh_addralign = __builtin_bswap64 (shdr_table[i]->sh_addralign);
			shdr_table[i]->sh_entsize = __builtin_bswap64 (shdr_table[i]->sh_entsize);
		}
	}
}

static void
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
	if (sh_type < sizeof (sh_type_names) / sizeof (sh_type_names[0])
	    && sh_type_names[sh_type] != NULL)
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
		char * buffer = malloc (16 * sizeof (char));
		sprintf (buffer, "0x%08x", sh_type);
		printf ("%-16s", buffer);
		free (buffer);
	}
}

void
print_elf32_section_header_table (Elf32_Shdr ** shdr_table)
{
}

void
print_elf64_section_header_table (FILE * elf_file, Elf64_Shdr ** shdr_table)
{
	const Elf64_Shdr * shstr_header = NULL;
	char * shstr = NULL;

	if (e_shstrndx != SHN_UNDEF && e_shstrndx < e_shnum)
		shstr_header = shdr_table[e_shstrndx];

	if (shstr_header != NULL && shstr_header->sh_size <= SIZE_MAX
	    && shstr_header->sh_offset <= LONG_MAX
	    && fseek (elf_file, (long) shstr_header->sh_offset, SEEK_SET) == 0)
	{
		shstr = malloc ((size_t) shstr_header->sh_size);
		if (shstr != NULL
		    && fread (shstr, 1, (size_t) shstr_header->sh_size, elf_file) != shstr_header->sh_size)
		{
			free (shstr);
			shstr = NULL;
		}
	}

	printf ("%-16s%-32s%-16s%-16s%-16s%-16s%-16s%-16s%-16s%-16s%-16s\n", "index", "sh_name", "sh_type", "sh_flags", "sh_addr", "sh_offset", "sh_size", "sh_link", "sh_info", "sh_addralign", "sh_entsize");
	
	char * buffer = malloc (16 * sizeof (char));
	for (int i = 0; i < e_shnum; i++)
	{
		const Elf64_Shdr * shdr = shdr_table[i];
		printf ("%-16d", i);

		if (shstr != NULL && shdr->sh_name < shstr_header->sh_size
		    && memchr (&shstr[shdr->sh_name], '\0',
		               (size_t) (shstr_header->sh_size - shdr->sh_name)) != NULL)
		{
			printf ("%-32s", & shstr[shdr->sh_name]);
		}

		print_sh_type (shdr->sh_type);

		sprintf (buffer, "0x%08llx", shdr->sh_flags);
		printf ("%-16s", buffer);
		sprintf (buffer, "0x%08llx", shdr->sh_addr);
		printf ("%-16s", buffer);
		sprintf (buffer, "0x%08llx", shdr->sh_offset);
		printf ("%-16s", buffer);
		sprintf (buffer, "0x%08llx", shdr->sh_size);
		printf ("%-16s", buffer);

		printf ("%-16d", shdr->sh_link);
		printf ("%-16d", shdr->sh_info);
		printf ("%-16lld", shdr->sh_addralign);
		printf ("%-16lld", shdr->sh_entsize);
		printf ("\n");
	}
	free (shstr);
	free (buffer);
}

int
main ()
{
	FILE * elf_file = fopen ("test.so", "rb");
	if (is_elf (elf_file))
	{
		return 0;
	}

	host_data = host_is_little_endian () ? ELFDATA2LSB : ELFDATA2MSB;
	ei_class = get_ei_class (elf_file);
	ei_data = get_ei_data (elf_file);

	Elf32_Ehdr * elf32_ehdr;
	Elf64_Ehdr * elf64_ehdr;
	Elf32_Shdr ** elf32_shdr_table;
	Elf64_Shdr ** elf64_shdr_table;
	switch (ei_class)
	{
	case ELFCLASS32:
		elf32_ehdr = malloc (sizeof (Elf32_Ehdr));
		get_elf32_header (elf_file, elf32_ehdr);
		elf32_shdr_table = malloc (e_shnum * sizeof (Elf64_Shdr *));
		get_elf32_section_header_table (elf_file, elf32_shdr_table);
		break;
	case ELFCLASS64:
		elf64_ehdr = malloc (sizeof (Elf64_Ehdr));
		get_elf64_header (elf_file, elf64_ehdr);
		elf64_shdr_table = malloc (e_shnum * sizeof (Elf64_Shdr *));
		get_elf64_section_header_table (elf_file, elf64_shdr_table);
		// print_elf64_section_header_table (elf_file, elf64_shdr_table);
		break;
	}

	return 0;
}
