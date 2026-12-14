#include <stdio.h>

// توابع ساخته‌شده با LLVM را فراخوانی می‌کنیم
extern int add(int a, int b);

int main() {
    printf("Result from HolyC compiled function: %d\n", add(12, 28));
    return 0;
}