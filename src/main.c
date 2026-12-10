/* SPDX-License-Identifier: Apache-2.0 */
#include "cube_plugin.h"

enum { SET_600 = 1, SET_1200 = 2, AUTO = 3 };
static const cube_host_v1 *host;
static int32_t failed;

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
  failed = 0;
  return 0;
}

static int32_t deactivate(void) {
  host = NULL;
  failed = 0;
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
  /* Deliberately inert: the user reserved this design entry for future work. */
  ui->row(ui->parent, "自定义", NULL, 0, CUBE_ROW_INFO);
  /* Figma 7:687 has 8px inner gaps, 9px before the final switch. */
  ui->row(ui->parent, "", NULL, 1, CUBE_ROW_INFO | CUBE_ROW_GAP);
  if (available)
    ui->row(ui->parent, "自动亮度", NULL, AUTO,
            CUBE_ROW_SWITCH | (automatic ? CUBE_ROW_CHECKED : 0));
  else
    ui->row(ui->parent, "自动亮度", "不可用", 0, CUBE_ROW_INFO);
  if (failed)
    ui->row(ui->parent, "设置失败", "请重试", 0, CUBE_ROW_INFO);
  return 0;
}

static int32_t event(uint32_t page, uint32_t action) {
  if (!host || page || !supported()) return -22;
  int32_t result;
  if (action == SET_600 || action == SET_1200) {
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
