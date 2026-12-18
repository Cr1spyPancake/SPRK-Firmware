#include <stdio.h>
#include "sprk/link.h"

void app_main(void)
{
    int i = 0;
    while (1)
    {
       i++;
       if (i == 32) i = 0;
    }
}
