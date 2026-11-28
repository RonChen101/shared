#include <stdio.h>

typedef int v4si __attribute__ ((vector_size (sizeof (int) * 4)));

void print_v4si (v4si v);

int
main ()
{
	int a [4] = {1, 1, 1, 1};
//	错误方式：
//	a = a * 2;
//	test.c: In function ‘main’:
//	test.c:12:15: error: invalid operands to binary * (have ‘int *’ and ‘int’)
//	   12 |         a = a * 2;
//	      |             ~ ^
//	      |             |
//	      |             int *

//	正确方式：
	for (int i = 0; i < 4; i++) a [i] = a [i] * 2;

	printf ("定义v = {1, 2, 3, 4}\n");
	v4si v = {1, 2, 3, 4};
	print_v4si (v);

	printf ("运行v = v * 2\n");
	v = v * 2;
	print_v4si (v);

	printf ("运行v = v - 1\n");
	v = v - 1;
	print_v4si (v);

	printf ("运行v [2] = 0\n");
	v [2] = 0;
	print_v4si (v);

	printf ("定义w = {2, 3, 5, 7}\n运行v = v + w\n");
	v4si w = {2, 3, 5, 7};
	v = v + w;
	print_v4si (v);

	printf ("运行v = v * w\n");
	v = v * w;
	print_v4si (v);

	return 0;
}

void
print_v4si (v4si v)
{
	for (int i = 0; i < 4; i++)
	{
		printf ("%d\t", v [i]);
	}
	printf ("\n\n");
}
