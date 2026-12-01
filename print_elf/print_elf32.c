#include <stdio.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "print_elf.h"

Elf32_Ehdr * elf32_ehdr;
Elf32_Shdr ** elf32_shdr_table;
Elf32_Sym ** elf32_symbol_table;

bool
get_elf32_header (void)
{
	if (
		elf32_ehdr == NULL ||
		!read_elf_data (0, elf32_ehdr, sizeof (Elf32_Ehdr))
	)
		return false;

	if (host_data != ei_data)
	{
		elf32_ehdr->e_type = __builtin_bswap16 (elf32_ehdr->e_type);
		elf32_ehdr->e_machine = __builtin_bswap16 (elf32_ehdr->e_machine);
		elf32_ehdr->e_version = __builtin_bswap32 (elf32_ehdr->e_version);
		elf32_ehdr->e_entry = __builtin_bswap32 (elf32_ehdr->e_entry);
		elf32_ehdr->e_phoff = __builtin_bswap32 (elf32_ehdr->e_phoff);
		elf32_ehdr->e_shoff = __builtin_bswap32 (elf32_ehdr->e_shoff);
		elf32_ehdr->e_flags = __builtin_bswap32 (elf32_ehdr->e_flags);
		elf32_ehdr->e_ehsize = __builtin_bswap16 (elf32_ehdr->e_ehsize);
		elf32_ehdr->e_phentsize = __builtin_bswap16 (elf32_ehdr->e_phentsize);
		elf32_ehdr->e_phnum = __builtin_bswap16 (elf32_ehdr->e_phnum);
		elf32_ehdr->e_shentsize = __builtin_bswap16 (elf32_ehdr->e_shentsize);
		elf32_ehdr->e_shnum = __builtin_bswap16 (elf32_ehdr->e_shnum);
		elf32_ehdr->e_shstrndx = __builtin_bswap16 (elf32_ehdr->e_shstrndx);
	}
	if (
		elf32_ehdr->e_ehsize < sizeof (Elf32_Ehdr) ||
		elf32_ehdr->e_version != EV_CURRENT ||
		!elf_table_fits (0, 1, elf32_ehdr->e_ehsize)
	)
		return false;

	e_entry		= elf32_ehdr->e_entry;
	e_phoff		= elf32_ehdr->e_phoff;
	e_shoff		= elf32_ehdr->e_shoff;
	e_phentsize	= elf32_ehdr->e_phentsize;
	e_phnum		= elf32_ehdr->e_phnum;
	e_shentsize	= elf32_ehdr->e_shentsize;
	e_shnum		= elf32_ehdr->e_shnum;
	e_shstrndx	= elf32_ehdr->e_shstrndx;
	return true;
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
	if (
		e_type < sizeof (e_type_names) / sizeof (e_type_names[0]) &&
		e_type_names[e_type] != NULL
	)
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
		char buffer[sizeof ("0x00000000")];
		snprintf (buffer, sizeof (buffer), "0x%08" PRIx16, e_type);
		printf ("%-16s%-16s\n", "e_type", buffer);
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

	if (
		e_machine < sizeof (e_machine_names) / sizeof (e_machine_names[0]) &&
		e_machine_names[e_machine] != NULL
	)
		printf ("%-16s%-16s\n", "e_machine", e_machine_names[e_machine]);
	else
	{
		char buffer[sizeof ("0x00000000")];
		snprintf (buffer, sizeof (buffer), "0x%08" PRIx16, e_machine);
		printf ("%-16s%-16s\n", "e_machine", buffer);
	}
}

void
print_elf32_header (void)
{
	if (elf32_ehdr == NULL)
		return;

	char buffer[sizeof ("0x00000000")];

	print_e_type (elf32_ehdr->e_type);
	print_e_machine (elf32_ehdr->e_machine);

	snprintf (buffer, sizeof (buffer), "0x%08" PRIx32, elf32_ehdr->e_entry);
	printf ("%-16s" "%-16s\n", "e_entry", buffer);

	snprintf (buffer, sizeof (buffer), "0x%08" PRIx32, elf32_ehdr->e_phoff);
	printf ("%-16s%-16s\n", "e_phoff", buffer);

	snprintf (buffer, sizeof (buffer), "0x%08" PRIx32, elf32_ehdr->e_shoff);
	printf ("%-16s%-16s\n", "e_shoff", buffer);

	snprintf (buffer, sizeof (buffer), "0x%08" PRIx32, elf32_ehdr->e_flags);
	printf ("%-16s%-16s\n", "e_flags", buffer);

	snprintf (buffer, sizeof (buffer), "0x%08" PRIx32, elf32_ehdr->e_flags);
	printf ("%-16s%-16s\n", "e_flags", buffer);

	printf ("%-16s%-16" PRIu16 "\n", "e_phentsize", elf32_ehdr->e_phentsize);
	printf ("%-16s%-16" PRIu16 "\n", "e_phnum", elf32_ehdr->e_phnum);
	printf ("%-16s%-16" PRIu16 "\n", "e_shentsize", elf32_ehdr->e_shentsize);
	printf ("%-16s%-16" PRIu16 "\n", "e_shnum", elf32_ehdr->e_shnum);
	printf ("%-16s%-16" PRIu16 "\n", "e_shstrndx", elf32_ehdr->e_shstrndx);
}

static bool
elf32_string_table_fits (uint32_t index)
{
	if (index >= e_shnum)
		return false;

	const Elf32_Shdr * shdr = elf32_shdr_table[index];
	if (
		shdr == NULL ||
		shdr->sh_type != SHT_STRTAB
	)
		return false;

	return elf_table_fits (shdr->sh_offset, shdr->sh_size, 1);
}

bool
get_elf32_section_header_table (void)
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
		elf32_shdr_table == NULL ||
		e_shoff == 0 ||
		e_shentsize < sizeof (Elf32_Shdr) ||
		!elf_table_fits (e_shoff, e_shnum, e_shentsize)
	)
		return false;

	size_t sections_read = 0;
	for (; sections_read < e_shnum; sections_read++)
	{
		uint64_t offset = e_shoff + (uint64_t) sections_read * e_shentsize;
		Elf32_Shdr * shdr = malloc (sizeof (Elf32_Shdr));
		if (
			shdr == NULL ||
			!read_elf_data (offset, shdr, sizeof (Elf32_Shdr))
		)
		{
			free (shdr);
			goto cleanup_sections;
		}
		if (host_data != ei_data)
		{
			shdr->sh_name = __builtin_bswap32 (shdr->sh_name);
			shdr->sh_type = __builtin_bswap32 (shdr->sh_type);
			shdr->sh_flags = __builtin_bswap32 (shdr->sh_flags);
			shdr->sh_addr = __builtin_bswap32 (shdr->sh_addr);
			shdr->sh_offset = __builtin_bswap32 (shdr->sh_offset);
			shdr->sh_size = __builtin_bswap32 (shdr->sh_size);
			shdr->sh_link = __builtin_bswap32 (shdr->sh_link);
			shdr->sh_info = __builtin_bswap32 (shdr->sh_info);
			shdr->sh_addralign = __builtin_bswap32 (shdr->sh_addralign);
			shdr->sh_entsize = __builtin_bswap32 (shdr->sh_entsize);
		}
		elf32_shdr_table[sections_read] = shdr;
	}

	if (
		e_shstrndx != SHN_UNDEF &&
		!elf32_string_table_fits (e_shstrndx)
	)
		goto cleanup_sections;

	for (size_t i = 0; i < e_shnum; i++)
	{
		const Elf32_Shdr * shdr = elf32_shdr_table[i];
		if (shdr->sh_type != SHT_SYMTAB)
			continue;

		if (
			!elf32_string_table_fits (shdr->sh_link) ||
			!set_symbol_table (shdr->sh_offset, shdr->sh_size, shdr->sh_entsize,
			                   shdr->sh_link, sizeof (Elf32_Sym), sizeof (Elf32_Sym *))
		)
			goto cleanup_sections;
	}
	return true;

cleanup_sections:
	reset_symbol_table ();
	for (size_t i = 0; i < sections_read; i++)
	{
		free (elf32_shdr_table[i]);
		elf32_shdr_table[i] = NULL;
	}
	return false;
}

void
print_elf32_section_header_table (void)
{
	if (
		elf32_shdr_table == NULL &&
		e_shnum != 0
	)
		return;

	const Elf32_Shdr * shstr_header = NULL;
	char * shstr = NULL;

	if (
		e_shstrndx != SHN_UNDEF &&
		elf32_string_table_fits (e_shstrndx)
	)
		shstr_header = elf32_shdr_table[e_shstrndx];

	if (shstr_header != NULL)
		shstr = read_string_table (shstr_header->sh_offset, shstr_header->sh_size);

	printf ("%-8s%-24s%-16s%-16s%-16s%-16s%-16s%-8s%-8s%-16s%-8s\n",
	        "index", "sh_name", "sh_type", "sh_flags", "sh_addr", "sh_offset",
	        "sh_size", "sh_link", "sh_info", "sh_addralign", "sh_entsize");

	char buffer[sizeof ("0x00000000")];
	for (size_t i = 0; i < e_shnum; i++)
	{
		const Elf32_Shdr * shdr = elf32_shdr_table[i];
		if (shdr == NULL)
			continue;

		const char * name = "";
		if (
			shstr != NULL &&
			shdr->sh_name < shstr_header->sh_size &&
			memchr (&shstr[shdr->sh_name], '\0', shstr_header->sh_size - shdr->sh_name) != NULL
		)
		{
			name = &shstr[shdr->sh_name];
		}

		printf ("%-8zu%-24s", i, name);
		print_sh_type (shdr->sh_type);

		snprintf (buffer, sizeof (buffer), "0x%08" PRIx32, shdr->sh_flags);
		printf ("%-16s", buffer);
		snprintf (buffer, sizeof (buffer), "0x%08" PRIx32, shdr->sh_addr);
		printf ("%-16s", buffer);
		snprintf (buffer, sizeof (buffer), "0x%08" PRIx32, shdr->sh_offset);
		printf ("%-16s", buffer);
		snprintf (buffer, sizeof (buffer), "0x%08" PRIx32, shdr->sh_size);
		printf ("%-16s", buffer);

		printf ("%-7" PRIu32 " %-7" PRIu32 " %-15" PRIu32 " %-8" PRIu32 "\n",
		        shdr->sh_link, shdr->sh_info, shdr->sh_addralign, shdr->sh_entsize);
	}
	free (shstr);
}

bool
get_elf32_symbol_table (void)
{
	if (symtab_num == 0)
		return true;

	if (
		elf32_symbol_table == NULL ||
		symtab_entsize < sizeof (Elf32_Sym) ||
		!elf_table_fits (symtab_offset, symtab_num, symtab_entsize)
	)
		return false;

	size_t i;
	for (i = 0; i < symtab_num; i++)
	{
		uint64_t offset = symtab_offset + (uint64_t) i * symtab_entsize;
		Elf32_Sym * sym = malloc (sizeof (Elf32_Sym));
		if (
			sym == NULL ||
			!read_elf_data (offset, sym, sizeof (Elf32_Sym))
		)
		{
			free (sym);
			break;
		}

		if (host_data != ei_data)
		{
			sym->st_name = __builtin_bswap32 (sym->st_name);
			sym->st_value = __builtin_bswap32 (sym->st_value);
			sym->st_size = __builtin_bswap32 (sym->st_size);
			sym->st_shndx = __builtin_bswap16 (sym->st_shndx);
		}
		elf32_symbol_table[i] = sym;
	}

	if (i == symtab_num)
		return true;

	for (size_t j = 0; j < i; j++)
	{
		free (elf32_symbol_table[j]);
		elf32_symbol_table[j] = NULL;
	}
	return false;
}
