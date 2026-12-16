#pragma once

#include <stdbool.h>

#include "ui/theme.h"

extern const Theme DEFAULT_THEME;

Theme default_theme_for(bool portrait);
Theme default_menu_theme(const Theme *base);
Theme default_cover_flow_theme(const Theme *base);
