volatile unsigned int *const LED = (unsigned int *)0x40000000;
unsigned int mul(unsigned int a, unsigned int b) { return a * b / 7; }
int main(void) { unsigned int i = 0; for (;;) { *LED = mul(i, 3); i++; } }
