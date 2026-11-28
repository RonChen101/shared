#include <stdio.h>

#define ABC
#define DEF
#define GHI
#define to_string(x) #x

int
main ()
{
	printf (to_string(DEF));
	printf ("\n");

	return 0;
}
