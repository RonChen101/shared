#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

int
multi_two (int a)
{
	return a * 2;
}

int
main ()
{
	size_t pagesize = sysconf (_SC_PAGESIZE);
	void * temp = mmap (
		NULL,
		pagesize,
		PROT_READ | PROT_WRITE,
		MAP_PRIVATE | MAP_ANONYMOUS,
		-1,
		0
	);
	// 写入数据
	memcpy (temp, (const int[]) {1234}, sizeof (int));
	printf ("temp = %d\n", * (int *) temp);
	// 写入函数
	mprotect (temp, pagesize, PROT_EXEC | PROT_WRITE);
	void (* func) () = temp;
	memcpy (temp, (const unsigned char[]) {0xc3}, 1);
	func ();
	// 写入汇编
	int (* add) (int, int) = (int (*) (int, int)) temp;
	const unsigned char code[] = {
		0x89,	0xf8,	// mov eax, edi  把第一个参数放进 eax
		0x01,	0xf0,	// add eax, esi  加上第二个参数
		0xc3			// ret
	};
	memcpy (temp, code, sizeof (code));
	printf ("add (3, 7) = %d\n", add (3, 7));
	// 打印函数信息，函数体，打印出来是机器码
	printf ("multi_two = %p\n", multi_two);
	unsigned char * bytes = (unsigned char *) multi_two;
	for (int i = 0; bytes[i] != 0xc3; i++)
	{
		printf ("%02x\n", bytes[i]);
	}
	printf ("c3\n");

	return 0;
}
