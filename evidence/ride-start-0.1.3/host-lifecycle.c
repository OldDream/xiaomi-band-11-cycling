#include "ride_start_179.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

enum { STATE=0x2008cca0, CREATE=0x2008ccec, FLAGS=0x20084ad0, BASE=0x3c100000 };
static unsigned char heap[512];
static unsigned writes, scenario;
static bool parameters_ready;
struct hook { uintptr_t replacement; bool active; };
static struct hook hooks[3];
static const uint32_t native_methods[6] = {
    0x0c5b09f9, 0x0c5ad24d, 0x0c5b0c95, 0x0c5b4c99, 0x0c5b0d55, 0x0c5b0ab1
};
static void put(unsigned offset, uint32_t value) { memcpy(heap+offset, &value, 4); }
static bool read_memory(void *cookie, uint32_t address, void *out, size_t length)
{
    (void)cookie;
    uint32_t value;
    switch (address) {
    case CREATE: value=0x0c5be409; break;
    case FLAGS: value=0x0c691831; break;
    case 0x200c8ac8: value=BASE; break;
    case 0x200c94e8: value=6; break;
    case STATE+0x3c: value=parameters_ready ? BASE+224 : 0; break;
    default:
        if (address < BASE || address-BASE > sizeof(heap)-length) return false;
        memcpy(out, heap+(address-BASE), length);
        return true;
    }
    assert(length == 4);
    memcpy(out, &value, 4);
    return true;
}
static bool write_ids(void *cookie, uint32_t address, uint8_t old_main,
                      uint8_t old_speed, uint8_t main, uint8_t speed)
{
    (void)cookie;
    assert(address == BASE+272+69);
    unsigned char *cards=heap+(address-BASE);
    assert(cards[12] == old_main && cards[48] == old_speed);
    assert(old_main == 5 && old_speed == 19 && main == 19 && speed == 5);
    cards[12]=main;
    cards[48]=speed;
    writes++;
    return true;
}
static void native_flags(uint32_t state, uint32_t flags) { (void)state; assert(flags == 0); }
static void *native_provider(void *result, uint32_t provider, uint32_t event, uint32_t parameters)
{
    assert(provider == BASE+160 && event == 8);
    assert(parameters == BASE+224 || scenario == 6);
    assert(!hooks[2].active);
    uint32_t answer[2]={0x12345678, 0xabcdef01};
    memcpy(result, answer, sizeof(answer));
    return result;
}
static void native_create(uint32_t state, uint32_t view)
{
    assert(state == STATE && view == 77);
    void (*flags)(uint32_t,uint32_t) = hooks[1].active ?
        (void (*)(uint32_t,uint32_t))hooks[1].replacement : native_flags;
    flags(STATE,0);
    assert(!hooks[1].active);
    if (scenario == 1) return;
    parameters_ready=true;
    void *(*provider)(void *,uint32_t,uint32_t,uint32_t) = hooks[2].active ?
        (void *(*)(void *,uint32_t,uint32_t,uint32_t))hooks[2].replacement : native_provider;
    uint32_t output[2];
    assert(provider(output,BASE+160,8,BASE+224+(scenario == 6 ? 4 : 0)) == output);
    assert(output[0] == 0x12345678 && output[1] == 0xabcdef01);
}
static int index_for(uintptr_t target)
{
    if (target == CREATE) return 0;
    if (target == FLAGS) return 1;
    assert(target == BASE+160+8);
    return 2;
}
static int32_t install(const struct canopus_context_v1 *ctx, uintptr_t target,
                       uintptr_t replacement, uintptr_t *original, canopus_hook_type_t type)
{
    (void)ctx;
    assert(type == CANOPUS_HOOK_POINTER);
    int index=index_for(target);
    if ((scenario == 4 && index == 1) || (scenario == 5 && index == 2) ||
        (scenario == 7 && index == 0)) return -12;
    assert(!hooks[index].active);
    uintptr_t originals[3]={(uintptr_t)native_create, (uintptr_t)native_flags, (uintptr_t)native_provider};
    *original=originals[index];
    hooks[index]=(struct hook){replacement,true};
    return index;
}
static int32_t uninstall(const struct canopus_context_v1 *ctx, int32_t id)
{
    (void)ctx;
    assert(id >= 0 && id < 3 && hooks[id].active);
    hooks[id].active=false;
    return 0;
}
int main(void)
{
    const struct ride_memory memory={.read=read_memory,.write_ids=write_ids};
    const struct canopus_hook_obj service={.install=install,.uninstall=uninstall};
    const struct canopus_context_v1 context={.hook=&service};
    const uint32_t records[7][3]={{4,5,4},{5,8,10},{69,6,5},{72,7,6},{19,8,10},{68,8,10},{20,8,10}};
    for (scenario=0; scenario<=7; scenario++) {
        memset(heap,0,sizeof(heap));
        memset(hooks,0,sizeof(hooks));
        writes=0;
        parameters_ready=false;
        put(0,BASE+32);
        put(8,BASE+160);
        put(32+0x74,STATE);
        put(160,BASE+200);
        memcpy(heap+164,native_methods,sizeof(native_methods));
        put(200,scenario == 3 ? 0 : BASE);
        put(224,6);
        put(224+0x20,BASE+272);
        memcpy(heap+272+69,records,sizeof(records));
        assert(ride_start_prepare_179(&memory) == 0);
        int activated=ride_start_activate_179(&context,&memory);
        if (scenario == 7) {
            assert(activated < 0);
        } else {
            assert(activated == 0 && hooks[0].active);
            ((void (*)(uint32_t,uint32_t))hooks[0].replacement)(STATE,77);
            assert(!hooks[1].active && !hooks[2].active);
            assert(writes == (scenario == 0 || scenario == 2 ? 1u : 0u));
        }
        assert(ride_start_deactivate_179() == 0);
        assert(!hooks[0].active && !hooks[1].active && !hooks[2].active);
    }
    puts("PASS: native result ABI, early swap, constructor early return, ownership and payload rejection, partial-hook failures, and cleanup");
}
