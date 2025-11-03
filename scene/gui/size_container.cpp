/**************************************************************************/
/*  size_container.cpp                                                    */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#include "size_container.h"

void SizeContainer::set_custom_minimum_size(const Size2 &p_custom) {
	if ((p_custom.x > maximum_size.x && maximum_size.x > 0) || (p_custom.y > maximum_size.y && maximum_size.y > 0)) {
		return;
	}

	Control::set_custom_minimum_size(p_custom);
}

void SizeContainer::set_size(const Size2 &p_size, bool p_keep_offsets) {
	Size2 size = p_size;
	if (maximum_size.x > 0) {
		size.x = MIN(size.x, maximum_size.x);
	}
	if (maximum_size.y > 0) {
		size.y = MIN(size.y, maximum_size.y);
	}

	Control::set_size(size, p_keep_offsets);
}

void SizeContainer::set_maximum_size(const Size2 &p_max_size) {
	if (maximum_size == p_max_size) {
		return;
	}
	maximum_size = p_max_size.maxf(0.0);
	set_size(get_minimum_size());
}

Size2 SizeContainer::get_maximum_size() const {
	return maximum_size;
}

Size2 SizeContainer::get_minimum_size() const {
	Size2 ms;
	bool expand_horizontal = false;
	bool expand_vertical = false;
	for (int i = 0; i < get_child_count(); i++) {
		Control *c = as_sortable_control(get_child(i), SortableVisibilityMode::VISIBLE);
		if (!c) {
			continue;
		}
		Size2 minsize = c->get_combined_minimum_size();
		Size2 maxsize = c->get_combined_maximum_size();
		ms = ms.max(minsize).max(maxsize);
		expand_horizontal = expand_horizontal || (c->get_h_size_flags() & SIZE_EXPAND);
		expand_vertical = expand_vertical || (c->get_v_size_flags() & SIZE_EXPAND);
	}

	if (maximum_size.x > 0 && (ms.x > maximum_size.x || expand_horizontal)) {
		ms.x = maximum_size.x;
	}
	if (maximum_size.y > 0 && (ms.y > maximum_size.y || expand_vertical)) {
		ms.y = maximum_size.y;
	}

	return ms;
}

void SizeContainer::_validate_property(PropertyInfo &p_property) const {
	// Remove FULL_RECT and other wide presets from the anchors_preset options
	// since they conflict with the maximum_size constraint.
	if (p_property.name == "anchors_preset") {
		Vector<String> options = p_property.hint_string.split(",");
		String new_hint_string;

		for (int i = 0; i < options.size(); i++) {
			Vector<String> parts = options[i].split(":");
			if (parts.size() == 2) {
				int preset_value = parts[1].to_int();
				if (preset_value != PRESET_LEFT_WIDE &&
						preset_value != PRESET_TOP_WIDE &&
						preset_value != PRESET_RIGHT_WIDE &&
						preset_value != PRESET_BOTTOM_WIDE &&
						preset_value != PRESET_VCENTER_WIDE &&
						preset_value != PRESET_HCENTER_WIDE &&
						preset_value != PRESET_FULL_RECT) {
					if (!new_hint_string.is_empty()) {
						new_hint_string += ",";
					}
					new_hint_string += options[i];
				}
			}
		}

		p_property.hint_string = new_hint_string;
	}
}

void SizeContainer::set_anchors_preset(LayoutPreset p_preset, bool p_keep_offsets) {
	// Prevent setting wide presets that would conflict with maximum_size
	if (p_preset == PRESET_LEFT_WIDE || p_preset == PRESET_TOP_WIDE ||
			p_preset == PRESET_RIGHT_WIDE || p_preset == PRESET_BOTTOM_WIDE ||
			p_preset == PRESET_VCENTER_WIDE || p_preset == PRESET_HCENTER_WIDE ||
			p_preset == PRESET_FULL_RECT) {
		WARN_PRINT("SizeContainer does not support wide anchor presets (including FULL_RECT) as they conflict with maximum_size constraints.");
		return;
	}

	Control::set_anchors_preset(p_preset, p_keep_offsets);
}

void SizeContainer::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_SORT_CHILDREN: {
			Size2 size = get_size();

			// Clamp container size to max_size if set
			if (maximum_size.x > 0) {
				size.x = MIN(size.x, maximum_size.x);
			}
			if (maximum_size.y > 0) {
				size.y = MIN(size.y, maximum_size.y);
			}

			for (int i = 0; i < get_child_count(); i++) {
				Control *c = as_sortable_control(get_child(i));
				if (!c) {
					continue;
				}

				// Fit child within the constrained size
				fit_child_in_rect(c, Rect2(Point2(), size));
			}
		} break;

		case NOTIFICATION_THEME_CHANGED: {
			update_minimum_size();
		} break;
	}
}

void SizeContainer::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_maximum_size", "maximum_size"), &SizeContainer::set_maximum_size);
	ClassDB::bind_method(D_METHOD("get_maximum_size"), &SizeContainer::get_maximum_size);

	ADD_PROPERTY(PropertyInfo(Variant::VECTOR2, "maximum_size"), "set_maximum_size", "get_maximum_size");
}

SizeContainer::SizeContainer() {
	set_clip_contents(true);
}
