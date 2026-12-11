/* SPDX-License-Identifier: Apache-2.0 */
#include "cube_plugin.h"

enum { SET_600 = 1, SET_1200 = 2, AUTO = 3, CUSTOM = 4, INPUT_DONE = 5 };
static const cube_host_v1 *host;
static int32_t failed;
static int pending;

static int supported(void) {
  return host && host->size >= offsetof(cube_host_v1, set_auto_brightness) +
                                 sizeof(host->set_auto_brightness) &&
         host->get_brightness && host->set_brightness &&
         host->get_auto_brightness && host->set_auto_brightness;
}

static int32_t activate(const cube_host_v1 *api) {
  if (!api || api->abi != CUBE_ABI_V1 ||
      api->size < offsetof(cube_host_v1, register_resource_sampler) || !api->redraw)
    return -71;
  host = api;
  failed = 0; pending=0;
  return 0;
}

static int32_t deactivate(void) {
  host = NULL;
  failed = 0; pending=0;
  return 0;
}

static const char *title(uint32_t page) {
  (void)page;
  return "亮度";
}

static void format_nit(char output[16], uint32_t value) {
  char reverse[10];
  uint32_t count = 0, end = 0;
  do { reverse[count++] = (char)('0' + value % 10); value /= 10; } while (value);
  while (count) output[end++] = reverse[--count];
  output[end++] = 'n'; output[end++] = 'i'; output[end++] = 't'; output[end] = 0;
}

static int numeric_supported(void) {
  return host && host->size>=offsetof(cube_host_v1,input_kind) && host->request_numeric && host->read_input;
}

static int32_t render(uint32_t page, const cube_ui_v1 *ui) {
  if (!host || page || !ui || ui->size < sizeof(*ui) ||
      ui->abi != CUBE_ABI_V1 || !ui->row)
    return -22;
  int32_t nit = -19, automatic = -19;
  if (supported()) {
    nit = host->get_brightness(host->owner);
    automatic = host->get_auto_brightness(host->owner);
  }
  int available = nit >= 0 && automatic >= 0;
  char value[16];
  if (nit >= 0) format_nit(value, (uint32_t)nit);
  ui->row(ui->parent, "当前亮度", nit >= 0 ? value : "不可用", 0, CUBE_ROW_INFO);
  ui->row(ui->parent, "600nit", NULL, SET_600, available ? CUBE_ROW_LINK : CUBE_ROW_INFO);
  ui->row(ui->parent, "1200nit", NULL, SET_1200, available ? CUBE_ROW_LINK : CUBE_ROW_INFO);
  ui->row(ui->parent, "自定义", NULL, available && numeric_supported() ? CUSTOM:0,
          available && numeric_supported() ? CUBE_ROW_LINK:CUBE_ROW_INFO);
  /* Figma 7:687 has 8px inner gaps, 9px before the final switch. */
  ui->row(ui->parent, "", NULL, 1, CUBE_ROW_INFO | CUBE_ROW_GAP);
  if (available)
    ui->row(ui->parent, "自动亮度", NULL, AUTO,
            CUBE_ROW_SWITCH | (automatic ? CUBE_ROW_CHECKED : 0));
  else
    ui->row(ui->parent, "自动亮度", "不可用", 0, CUBE_ROW_INFO);
  if (failed)
    ui->row(ui->parent, failed==2 ? "输入无效":failed==3 ? "键盘不可用":"设置失败",
            failed==2 ? "请输入1–1200nit":failed==3 ? "请先启用键盘":"请重试", 0, CUBE_ROW_INFO);
  return 0;
}

static int32_t event(uint32_t page, uint32_t action) {
  if (!host || page || !supported()) return -22;
  int32_t result;
  if (action==INPUT_DONE) {
    if (!pending || !numeric_supported()) return -22;
    uint8_t input[CUBE_INPUT_BYTES+1];uint32_t state=0,value=0;
    int32_t length=host->read_input(host->owner,input,sizeof(input),&state);
    pending=0;
    if (length<0 || state==CUBE_INPUT_CANCELLED) return 0;
    if (state!=CUBE_INPUT_ACCEPTED || cube_input_u32(input,(uint32_t)length,1,1200,&value)<0) {
      failed=2;host->redraw(host->owner);return 0;
    }
    result=host->set_brightness(host->owner,value);
  } else if (action==CUSTOM) {
    if (!numeric_supported()) return -22;
    int32_t value=host->get_brightness(host->owner);
    if (value<0) return value;
    uint8_t initial[11];uint32_t length=cube_format_u32(initial,(uint32_t)value);
    result=host->request_numeric(host->owner,initial,length,INPUT_DONE);
    pending=result==0;failed=result<0 ? 3:0;
    host->redraw(host->owner);return 0;
  } else if (action == SET_600 || action == SET_1200) {
    result = host->set_brightness(host->owner, action == SET_600 ? 600 : 1200);
  } else if (action == AUTO) {
    int32_t current = host->get_auto_brightness(host->owner);
    result = current < 0 ? current : host->set_auto_brightness(host->owner, !current);
  } else {
    return -22;
  }
  failed = result < 0;
  host->redraw(host->owner);
  return 0;
}

const cube_plugin_v1 cube_plugin = {
  .size = sizeof(cube_plugin_v1), .magic = CUBE_DESCRIPTOR_MAGIC,
  .abi = CUBE_ABI_V1, .id = "brightness", .page_count = 1,
  .activate = activate, .deactivate = deactivate,
  .title = title, .render = render, .event = event,
};
