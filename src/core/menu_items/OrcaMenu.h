#ifndef __ORCA_MENU_H__
#define __ORCA_MENU_H__

#include <MenuItemInterface.h>

class OrcaMenu : public MenuItemInterface {
public:
    OrcaMenu() : MenuItemInterface("ORCA") {}

    void optionsMenu(void) override;
    void drawIcon(float scale = 1) override;
    bool hasTheme() override { return false; }
    const String &themePath() override {
        static const String kEmptyThemePath = "";
        return kEmptyThemePath;
    }
};

#endif
