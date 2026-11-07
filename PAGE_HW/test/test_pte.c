#include <criterion/criterion.h>
#include <sf_types.h>
#include <pte.h>

/*
sf_va_vpn
*/
Test(sf_va_vpn, leve2A)
{
    sf_va_t test = 0xAULL<<30;
    int val = sf_va_vpn(test, 2);
    cr_assert_eq(val, 10, "expected:%d, received:%d", 10, val);
}
Test(sf_va_vpn, leve2B)
{
    sf_va_t test = 0xBBBBBAULL<<30;
    int val = sf_va_vpn(test, 2);
    cr_assert_eq(val, 442, "expected:%d, received:%d", 442, val);
}
Test(sf_va_vpn, leve2C)
{
 
    sf_va_t test = 0xFEAAFEAAFEAAFEAAULL;
    int val = sf_va_vpn(test, 2);
    cr_assert_eq(val, 171, "expected:%d, received:%d", 171, val);
}
Test(sf_va_vpn, leve1A)
{
    sf_va_t test = 0xFFFFFFEEEEEEEEEEULL;

    int val = sf_va_vpn(test, 1);
    cr_assert_eq(val, 375, "expected:%d, received:%d", 375, val);
}
Test(sf_va_vpn, leve0A)
{
    sf_va_t test = 0xFFFFFFEEEEEEEEEEULL;


    int val = sf_va_vpn(test, 0);
    cr_assert_eq(val, 238, "expected:%d, received:%d", 238, val);
}

