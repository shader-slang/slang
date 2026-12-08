//TEST:SIMPLE:
//TEST:SIMPLE: -file-system load-file
//TEST:SIMPLE: -file-system os

#include "../b.h"
#include "../c.h"

#include "./../b.h"

float test(float x)
{
	return foo(x) + bar(x);
}