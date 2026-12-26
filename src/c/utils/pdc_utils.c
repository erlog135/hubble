#include "pdc_utils.h"

#if !defined(PBL_PLATFORM_APLITE)

static void prv_scale_command_list_3_2(GDrawCommandList *list) {
  if (!list) {
    return;
  }

  uint32_t count = gdraw_command_list_get_num_commands(list);
  for (uint32_t i = 0; i < count; i++) {
    GDrawCommand *cmd = gdraw_command_list_get_command(list, i);
    if (!cmd) {
      continue;
    }

    uint16_t stroke_w = gdraw_command_get_stroke_width(cmd);
    if (stroke_w > 0) {
      uint16_t scaled_sw = (uint16_t)((stroke_w * 3 + 1) / 2);
      if (scaled_sw > 255) {
        scaled_sw = 255;
      }
      gdraw_command_set_stroke_width(cmd, (uint8_t)scaled_sw);
    }

    GDrawCommandType type = gdraw_command_get_type(cmd);
    uint16_t num_points = (type == GDrawCommandTypeCircle) ? 1 : gdraw_command_get_num_points(cmd);
    for (uint16_t p = 0; p < num_points; p++) {
      GPoint pt = gdraw_command_get_point(cmd, p);
      GPoint scaled_pt = GPoint(
        (int16_t)(((int32_t)pt.x * 3) / 2),
        (int16_t)(((int32_t)pt.y * 3) / 2)
      );
      gdraw_command_set_point(cmd, p, scaled_pt);
    }

    if (type == GDrawCommandTypeCircle) {
      uint16_t radius = gdraw_command_get_radius(cmd);
      gdraw_command_set_radius(cmd, (uint16_t)(((uint32_t)radius * 3) / 2));
    }
  }
}

void pdc_utils_scale_image_3_2(GDrawCommandImage *image) {
  if (!image) {
    return;
  }

  GSize bounds = gdraw_command_image_get_bounds_size(image);
  gdraw_command_image_set_bounds_size(image, GSize((bounds.w * 3) / 2, (bounds.h * 3) / 2));
  prv_scale_command_list_3_2(gdraw_command_image_get_command_list(image));
}

void pdc_utils_scale_sequence_3_2(GDrawCommandSequence *sequence) {
  if (!sequence) {
    return;
  }

  GSize bounds = gdraw_command_sequence_get_bounds_size(sequence);
  gdraw_command_sequence_set_bounds_size(sequence, GSize((bounds.w * 3) / 2, (bounds.h * 3) / 2));

  uint32_t num_frames = gdraw_command_sequence_get_num_frames(sequence);
  for (uint32_t f = 0; f < num_frames; f++) {
    GDrawCommandFrame *frame = gdraw_command_sequence_get_frame_by_index(sequence, f);
    if (!frame) {
      continue;
    }
    prv_scale_command_list_3_2(gdraw_command_frame_get_command_list(frame));
  }
}

#endif
