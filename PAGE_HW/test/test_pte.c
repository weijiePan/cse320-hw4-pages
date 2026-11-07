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

/*
sf_va_page_offset
*/
Test(page_offset, small1){
    sf_va_t test = 0x0FULL;
    sf_va_t val = sf_va_page_offset(test);
    int expected = 15;
    cr_assert_eq(val, expected, "expected:%d, received:%d", expected, val);
}
Test(page_offset, large1){
    sf_va_t test = 0xFFFULL;
    sf_va_t val = sf_va_page_offset(test);
    int expected = 4095;
    cr_assert_eq(val, expected, "expected:%d, received:%d", expected, val);
}
Test(level_span, level0){
    unsigned int level = 0;
    sf_va_t val = sf_va_level_span(level);
    sf_va_t expected =  4096;
    cr_assert_eq(val, expected, "expected:%d, received:%d", expected, val);
}
Test(level_span, level1){
    unsigned int level = 1;
    sf_va_t val = sf_va_level_span(level);
    sf_va_t expected =  2097152;
    cr_assert_eq(val, expected, "expected:%d, received:%d", expected, val);
}
Test(level_span, level2){
    unsigned int level = 2;
    sf_va_t val = sf_va_level_span(level);
    sf_va_t expected =  1073741824;
    cr_assert_eq(val, expected, "expected:%d, received:%d", expected, val);
}


