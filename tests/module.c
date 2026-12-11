/* SPDX-License-Identifier: Apache-2.0 */
#include "cube_plugin.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int32_t nit = 317, automatic = 1, failure;
static unsigned writes, redraws, count;
static struct { char title[64], value[32]; uint32_t action, flags; } rows[8];
static int32_t get(uint32_t owner) { assert(owner == 17); return nit; }
static int32_t get_auto(uint32_t owner) { assert(owner == 17); return automatic; }
static int32_t set(uint32_t owner, uint32_t value) {
  assert(owner == 17); ++writes;
  if (failure) return -19;
  nit = value; return 0;
}
static int32_t set_auto(uint32_t owner, uint32_t value) {
  assert(owner == 17); ++writes;
  if (failure) return -19;
  automatic = value; return 0;
}
static void redraw(uint32_t owner) { assert(owner == 17); ++redraws; }
static uint32_t row(uint32_t parent, const char *title, const char *value,
                    uint32_t action, uint32_t flags) {
  assert(parent == 9 && count < 8);
  snprintf(rows[count].title, sizeof(rows[count].title), "%s", title);
  snprintf(rows[count].value, sizeof(rows[count].value), "%s", value ? value : "");
  rows[count].action = action; rows[count++].flags = flags; return count;
}
static uint8_t input[CUBE_INPUT_BYTES+1];
static uint32_t input_state,input_length,completion;
static int32_t request_numeric(uint32_t owner,const uint8_t *initial,uint32_t length,uint32_t action) {
  assert(owner==17 && length<sizeof(input));memcpy(input,initial,length);input[length]=0;
  input_length=length;input_state=CUBE_INPUT_EDITING;completion=action;return 0;
}
static int32_t read_input(uint32_t owner,uint8_t *output,uint32_t capacity,uint32_t *state) {
  assert(owner==17 && capacity>input_length);memcpy(output,input,input_length+1);*state=input_state;return (int32_t)input_length;
}
static cube_host_v1 host = {
  .size=sizeof(host), .abi=1, .owner=17, .redraw=redraw,
  .get_brightness=get, .set_brightness=set,
  .get_auto_brightness=get_auto, .set_auto_brightness=set_auto,
  .request_numeric=request_numeric,.read_input=read_input,
};
static cube_ui_v1 ui = { .size=sizeof(ui), .abi=1, .owner=17, .parent=9, .row=row };
static void render(void) { count=0; assert(cube_plugin.render(0, &ui)==0); }
int main(void) {
  assert(cube_plugin.activate(NULL)<0);
  assert(cube_plugin.activate(&host)==0);
  render(); assert(count==6 && !strcmp(rows[0].value,"317nit"));
  assert(!strcmp(rows[1].title,"600nit") && !strcmp(rows[2].title,"1200nit"));
  assert(!strcmp(rows[3].title,"自定义") && rows[3].flags==CUBE_ROW_LINK && rows[3].action==4);
  assert(rows[4].flags==(CUBE_ROW_INFO|CUBE_ROW_GAP) && rows[4].action==1);
  assert(rows[5].flags==(CUBE_ROW_SWITCH|CUBE_ROW_CHECKED));
  for (unsigned i=0;i<count;++i) assert(!strstr(rows[i].title,"2000"));
  assert(cube_plugin.event(0,1)==0 && nit==600 && automatic==1);
  assert(cube_plugin.event(0,2)==0 && nit==1200 && automatic==1);
  assert(cube_plugin.event(0,3)==0 && automatic==0 && nit==1200);
  assert(cube_plugin.event(0,3)==0 && automatic==1);
  unsigned before=writes, refresh=redraws;
  assert(cube_plugin.event(0,0)<0 && cube_plugin.event(1,1)<0);
  assert(writes==before && redraws==refresh);
  failure=1; assert(cube_plugin.event(0,1)==0); render();
  assert(nit==1200 && !strcmp(rows[6].title,"设置失败"));
  failure=0; assert(cube_plugin.event(0,1)==0); render(); assert(count==6);
  assert(cube_plugin.event(0,4)==0 && !strcmp((char *)input,"600"));
  input_state=CUBE_INPUT_CANCELLED;before=writes;
  assert(cube_plugin.event(0,completion)==0 && writes==before && nit==600);
  assert(cube_plugin.event(0,4)==0);strcpy((char *)input,"888");input_length=3;input_state=CUBE_INPUT_ACCEPTED;
  assert(cube_plugin.event(0,completion)==0 && nit==888 && automatic==1);
  for (unsigned i=0;i<5;i++) {
    const char *invalid[]={"","0","1201","42949672960","1.5"};
    assert(cube_plugin.event(0,4)==0);strcpy((char *)input,invalid[i]);input_length=(uint32_t)strlen(invalid[i]);input_state=CUBE_INPUT_ACCEPTED;
    before=writes;assert(cube_plugin.event(0,completion)==0 && writes==before && nit==888);render();
    assert(!strcmp(rows[6].title,"输入无效"));
  }
  host.size=offsetof(cube_host_v1,get_brightness); render();
  assert(!strcmp(rows[0].value,"不可用") && rows[1].flags==CUBE_ROW_INFO);
  assert(cube_plugin.event(0,1)<0);
  assert(cube_plugin.deactivate()==0 && cube_plugin.render(0,&ui)<0);
  puts("brightness module passed: presets, auto, numeric custom, failures and old host");
}
