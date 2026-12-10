//
// Created by mkizub on 06.04.2026.
//

#ifndef PCH_H
#include "../pch.h"
#endif

#include "UIEditSystem.h"
#include "UILayout.h"
#include "UIMainDialog.h"
#include "../gal/Galaxy.h"
#include "../net/Spansh.h"

#include "../../ui/resource.h"
#include <winlamb/dialog_modal.h>

#undef small

class EntityCtrl {
public:
    EntityCtrl(UIEditSystem* ui, gal::spEntity& entity);
    virtual ~EntityCtrl();
    virtual void create();
    virtual void layout(UILayout& lo);
    virtual void on_ctrl_edit(HWND changed, WORD msg);
    virtual bool validate(bool* changed);
    virtual js::value value();
    void update_path();
    const char* icon_name();
    UIEditSystem* ui;
    gal::spEntity entity;
    std::string entity_name;
    std::vector<body_id_t> pathBodyID;
    int indent {};
    int icon_scale = 150; // percents
    bool deleted {};

    wl::svg_static icon_site;
    wl::label lbl_name;
};

class EntityDialog : public wl::dialog_modal {
public:
    EntityDialog(EntityCtrl* ctrl);
    void initialize();
    void relayout();
    void on_save();

    EntityCtrl* ctrl;
    std::vector<std::pair<TypeNav,std::string>> typeNavEntries;
    std::vector<EntityCtrl*> parentEntries;
    wl::font font;
    wl::label lbl_name;
    wl::textbox txt_name;
    wl::label lbl_type;
    wl::combobox cbx_type;
    wl::label lbl_parent;
    wl::combobox cbx_parent;
    wl::textbox txt_info;
    wl::svg_button btn_save;
    wl::svg_button btn_del;
};

bool compareBodyIDbyPath(const std::vector<body_id_t>& p1, const std::vector<body_id_t>& p2) {
    for (int i=0; i < 100; i++) {
        if (p1.size() <= i && p2.size() <= i)
            return false;
        if (p1.size() <= i)
            return true;
        if (p2.size() <= i)
            return false;
        auto b1 = p1[i];
        auto b2 = p2[i];
        if (b1 != b2)
            return unsigned(b1.val) < unsigned(b2.val);
    }
    return false;
}

UIEditSystem::UIEditSystem() : UIControl(true) {
    on_command(IDC_COMBO_TEMPLATES, [this](wl::params p) {
        if (HIWORD(p.wParam) == CBN_SELCHANGE) {
            auto nm = cb_system.get_entry_text(cb_system.get_selected_index());
            auto ss = gal::getStarSystem(toUtf8(nm), true, false);
            on_system_selected(ss);
        }
        if (HIWORD(p.wParam) == CBN_DROPDOWN) {
            init_systems_list();
        }
        return 0;
    });
    on_command(ID_RUN, [this](wl::params params) {
        on_system_import();
        return 0;
    });
    on_command(ID_SAVE, [this](wl::params params) {
        on_system_save();
        return 0;
    });
    on_command(ID_DELETE, [this](wl::params params) {
        on_system_delete();
        return 0;
    });
}

UIEditSystem::~UIEditSystem() {
}

void UIEditSystem::initialize() {
    SetDialogDpiChangeBehavior(hwnd(), DDC_DISABLE_ALL, DDC_DISABLE_ALL);

    RECT rect{};
    GetClientRect(hwnd(), &rect);
    int uiDpi = GetDpiForWindow(hwnd());
    int uiPercent = Cfg.getUiScalePercents();

    UILayout lo(uiDpi, uiPercent, rect);
    loCreateFont(font, uiDpi, uiPercent);

    lo.left += lo.border;
    lo.top += lo.border;
    lo.width -= 2*lo.border;
    int x = lo.left;
    int y = lo.top;
    int cb_w = lo.width - 3*(lo.btnh+lo.xgap);
    cb_system.create(hwnd(), IDC_COMBO_TEMPLATES, {x,y}, cb_w, wl::starbox::sort::UNSORTED);
    x += cb_w + lo.xgap;
    btn_import.create(hwnd(), ID_RUN, "task-run", lo.icsz, {x,y}, {lo.btnh,lo.btnh});
    x += cb_w + lo.xgap;
    btn_save.create(hwnd(), ID_SAVE, "icon-save", lo.icsz, {x,y}, {lo.btnh,lo.btnh});
    x += cb_w + lo.xgap;
    btn_del.create(hwnd(), ID_DELETE, "icon-del", lo.icsz, {x,y}, {lo.btnh,lo.btnh}).set_enabled(false);

    init_systems_list();
    relayout();
}

void UIEditSystem::clear() {
    controls.clear();
    nextTryId = 0;
    usedIds = {};
}

void UIEditSystem::init_systems_list() {
    cb_system.remove_all();

    if (gal::getCurrentStarSystem()->systemAddress && !contains(starSystems, gal::getCurrentStarSystem()->systemName))
        starSystems.insert(starSystems.begin(), gal::getCurrentStarSystem()->systemName);
    if (currStarSystem && !contains(starSystems, currStarSystem->systemName))
        starSystems.push_back(currStarSystem->systemName);
    if (!contains(starSystems, "Sol"))
        starSystems.push_back("Sol");
    for (int i=0; i < starSystems.size(); i++) {
        auto& name = starSystems[i];
        cb_system.add({toUtf16(name).c_str()});
    }
}

void UIEditSystem::on_system_import() {
    try {
        std::wstring wname = cb_system.get_text();
        if (wname.empty())
            return;
        auto ss = gal::getStarSystem(toUtf8(wname), true, false);
        if (ss && currStarSystem == ss) {
            HCURSOR hCursor = LoadCursor(NULL, IDC_WAIT);
            HCURSOR hOldCursor = SetCursor(hCursor);
            try {
                utc_timer timer = 2s;
                bool ok = Spansh::loadStarSystem(ss);
                while (!timer.expired())
                    Sleep(250);
                SetCursor(hOldCursor);
                if (ok)
                    LOG_WARNING("Updated '{}' from spansh.co.uk", ss->systemName);
                else
                    LOG_ERROR("Cannot update '{}' from spansh.co.uk", ss->systemName);
            } catch (...) {
                LOG_ERROR("Cannot update '{}' from spansh.co.uk", ss->systemName);
                SetCursor(hOldCursor);
            }
        }
        on_system_selected(ss);
    } catch (...) {
        LOG_ERROR("Error selecting star system");
    }
    return;
}

void UIEditSystem::on_system_save() {
    if (currStarSystem)
        currStarSystem->save();
    return;
}

void UIEditSystem::on_system_delete() {
    if (currStarSystem) {
        currStarSystem->wipe();
        currStarSystem->save();
        clear();
        relayout();
    }
    return;
}

std::unique_ptr<EntityCtrl> UIEditSystem::create_ctrl(gal::spEntity& entity) {
    return std::make_unique<EntityCtrl>(this, entity);
}

EntityCtrl* UIEditSystem::find_ctrl(body_id_t bodyId) {
    if (!bodyId.has_value())
        return nullptr;
    for (auto& ctrl : controls) {
        auto entity = ctrl->entity.get();
        if (entity->bodyId == bodyId)
            return ctrl.get();
    }
    return nullptr;
}

void UIEditSystem::sort_controls() {
    for (auto& ctrl : controls)
        ctrl->pathBodyID.clear();
    for (auto& ctrl : controls)
        ctrl->update_path();
    std::stable_sort(controls.begin(), controls.end(), [](const std::unique_ptr<EntityCtrl>& c1, const std::unique_ptr<EntityCtrl>& c2)->bool {
        const std::vector<body_id_t>& p1 = c1->pathBodyID;
        const std::vector<body_id_t>& p2 = c2->pathBodyID;
        for (int i=0; i < 100; i++) {
            if (p1.size() <= i && p2.size() <= i)
                return false;
            if (p1.size() <= i)
                return true;
            if (p2.size() <= i)
                return false;
            auto b1 = p1[i];
            auto b2 = p2[i];
            if (b1 != b2)
                return b1.val < b2.val;
        }
        return c1->entity->type < c2->entity->type;
    });
    std::vector<gal::Entity*> parents;
    parents.reserve(16);
    for (auto& ctrl : controls) {
        auto entity = ctrl->entity.get();
        if (entity->parentBodyId.has_value()) {
            while (!parents.empty() && parents.back()->bodyId != entity->parentBodyId)
                parents.pop_back();
        } else {
            parents.clear();
        }
        ctrl->indent = (int)parents.size();
        if (entity->bodyId.has_value())
            parents.push_back(entity);
    }
}

void UIEditSystem::on_ctrl_edit(int id, WORD msg) {
    HWND changedWnd = GetDlgItem(hwnd(), id);
    for (auto& cc : controls)
        cc->on_ctrl_edit(changedWnd, msg);
    bool has_deleted = false;
    for (auto it = controls.begin(); it != controls.end(); ) {
        auto c = (*it).get();
        if (c->deleted) {
            currStarSystem->removeEntity(c->entity);
            it = controls.erase(it);
            has_deleted = true;
        } else {
            ++it;
        }
    }
    if (has_deleted) {
        sort_controls();
        relayout();
    }
}

void UIEditSystem::on_update() {
    if (currStarSystem) {
        btn_save.set_enabled(currStarSystem->needCoreSave || currStarSystem->needBlobSave);
        btn_del.set_enabled(true);
    } else {
        btn_save.set_enabled(false);
        btn_del.set_enabled(false);
    }
}

bool UIEditSystem::validate() const {
    changed = false;
    valid = true;
    for (auto& cc : controls) {
        if (!cc->validate(&changed))
            valid = false;
    }

    return valid;
}

void UIEditSystem::relayout(bool scroll_to_top) {
    if (scroll_to_top)
        reset_scroll(true);

    RECT rect{};
    GetClientRect(hwnd(), &rect);

    int uiPercent = Cfg.getUiScalePercents();
    int uiDpi = GetDpiForWindow(hwnd());
    UILayout lo(uiDpi, uiPercent, rect);
    if (uiDpi != scaled_to_dpi) {
        scaled_to_dpi = uiDpi;
        loCreateFont(font, uiDpi, uiPercent);
        lo.font = &font;
        font.set_on(cb_system);
    }
    btn_import.set_icon_size(lo.icsz);
    btn_save.set_icon_size(lo.icsz);
    btn_del.set_icon_size(lo.icsz);

    panel_width = lo.width;
    panel_height = lo.height;
    lo.left += lo.xgap;
    lo.width -= 2*lo.xgap;
    lo.top += lo.border - scroll_pos;

    lo.wpi = BeginDeferWindowPos(100);

    int x = lo.left;
    int y = lo.top;
    int cb_w = lo.width - 3*(lo.btnh+lo.xgap);
    lo.wpi = DeferWindowPos(lo.wpi, cb_system.hwnd(), nullptr, x, y, cb_w, lo.height, SWP_NOZORDER);
    x += cb_w + lo.xgap;
    lo.wpi = DeferWindowPos(lo.wpi, btn_import.hwnd(), nullptr, x, y, lo.btnh, lo.btnh, SWP_NOZORDER);
    x += lo.btnh + lo.xgap;
    lo.wpi = DeferWindowPos(lo.wpi, btn_save.hwnd(), nullptr, x, y, lo.btnh, lo.btnh, SWP_NOZORDER);
    x += lo.btnh + lo.xgap;
    lo.wpi = DeferWindowPos(lo.wpi, btn_del.hwnd(), nullptr, x, y, lo.btnh, lo.btnh, SWP_NOZORDER);

    lo.top += lo.btnh + lo.vgap;

    for (auto& cc : controls)
        cc->layout(lo);

    params_height = lo.top + scroll_pos + 5*lo.vrow;

    EndDeferWindowPos(lo.wpi);

    reset_scroll(false);
}

void UIEditSystem::on_system_selected(gal::spStarSystem starSystem) {
    clear();
    currStarSystem = starSystem;
    if (!currStarSystem)
        return;

    beginControls();
    auto entities = currStarSystem->getEntitiesSnapshot();
    for (auto& b : entities) {
        controls.push_back(create_ctrl(b));
        controls.back()->create();
    }
    sort_controls();
    endControls();
    relayout(true);

    validate();
}



EntityCtrl::EntityCtrl(UIEditSystem *ui, gal::spEntity &entity)
    : ui(ui)
    , entity(entity)
{
    if (entity->type == TypeNav::USS /*&& !entity->name.empty() && !entity->nloc.empty()*/) {
        entity_name = entity->name;
        if (!entity->getLocalisedName().empty())
            entity_name.append(" / ").append(entity->getLocalisedName());
    }
    else if (!entity->getLocalisedName().empty())
        entity_name = entity->getLocalisedName();
    else
        entity_name = entity->name;
    if (auto ss = ui->currStarSystem.get()) {
        if (entity->type == TypeNav::Planet) {
            if (entity_name.starts_with(ss->systemName))
                entity_name = entity_name.substr(ss->systemName.size() + 1);
        }
    }
    if (entity_name.empty())
        entity_name = std::format("{} ({})", enum_name<TypeNav>(entity->type), entity->bodyId.val);
}

EntityCtrl::~EntityCtrl() {
    ui->freeCtrl(icon_site);
    ui->freeCtrl(lbl_name);
}

void EntityCtrl::create() {
    icon_site.create(ui->hwnd(), ui->nextID(), icon_name(), 2*LO_ICN_S, {0, 0}, {48, 48});
    icon_site.style.set_style(true, SS_NOTIFY);

    lbl_name.create(ui->hwnd(), ui->nextID(), toUtf16(entity_name).c_str(), {50, 0}, {200, 48});
    lbl_name.style.set_style(true, SS_WORDELLIPSIS|SS_NOTIFY);
    ui->font.set_on(lbl_name);
}

void EntityCtrl::layout(UILayout &lo) {
    if (lo.font) {
        lo.font->set_on(lbl_name);
    }
    icon_site.set_icon_size(lo.vrow * icon_scale / 100);

    int offs = 2 * indent * lo.hgap;
    int h = icon_scale*lo.vrow/100 + lo.vgap;
    int x = lo.left + offs;
    int y = lo.top;
    int w_icn = h;
    int w_lbl = lo.width - offs - w_icn - lo.hgap;
    lo.wpi = DeferWindowPos(lo.wpi, icon_site.hwnd(), nullptr, x, y, w_icn, h, SWP_NOZORDER);
    x += w_icn + lo.hgap;
    y += (h-lo.vrow)/2;
    lo.wpi = DeferWindowPos(lo.wpi, lbl_name.hwnd(), nullptr, x, y, w_lbl, lo.vrow, SWP_NOZORDER);

    lo.top += h + lo.vgap;
}

void EntityCtrl::on_ctrl_edit(HWND changed, WORD msg) {
    if (msg == STN_CLICKED && (changed == icon_site.hwnd() || changed == lbl_name.hwnd())) {
        static utc_timer lastClick;
        if (lastClick.started() && !lastClick.expired())
            return;
        EntityDialog dlg(this);
        dlg.show(ui);
        ui->validate();
        lastClick = 1s;
    }
}

bool EntityCtrl::validate(bool *changed) {
    return false;
}

js::value EntityCtrl::value() {
    return js::value();
}

void EntityCtrl::update_path() {
    if (!this->pathBodyID.empty())
        return;
    EntityCtrl* pc = ui->find_ctrl(entity->parentBodyId);
    if (!pc || pc == this) {
        this->pathBodyID.clear();
    } else {
        pc->update_path();
        this->pathBodyID.reserve(pc->pathBodyID.size()+1);
        this->pathBodyID = pc->pathBodyID;
    }
    this->pathBodyID.push_back(entity->bodyId);
}

const char* EntityCtrl::icon_name() {
    icon_scale = 150;
    switch (entity->type) {
    case TypeNav::Other:
    case TypeNav::Error:
    case TypeNav::NotExplored:
    case TypeNav::Signal:
    case TypeNav::WarZone:
    case TypeNav::ResSite:
    case TypeNav::USS:
    case TypeNav::StarSystem:       break;
    case TypeNav::Body:             break;
    case TypeNav::Barycenter:                           return "body-barycenter";
    case TypeNav::Ring:             icon_scale = 100;   return "body-barycenter";
    case TypeNav::AsteroidCluster:  icon_scale = 100;   return "body-asteroid-cluster";
    case TypeNav::Star:             icon_scale = 200;   return "body-star";
    case TypeNav::Planet:           icon_scale = 200;   return "body-planet";
    case TypeNav::NavBeacon:
    case TypeNav::TouristBeacon:
    case TypeNav::Codex:
    case TypeNav::Titan:
    case TypeNav::AnySite:
    case TypeNav::SpaceStation:     break;
    case TypeNav::Orbis:            icon_scale = 200;   return "site-orbis";
    case TypeNav::Ocellus:          icon_scale = 200;   return "site-ocellus";
    case TypeNav::Dodec:            icon_scale = 200;   return "site-dodec";
    case TypeNav::Coriolis:         icon_scale = 200;   return "site-coriolis";
    case TypeNav::AsteroidBase:     icon_scale = 200;   return "site-asteroid-base";
    case TypeNav::SpaceOutpost:                         return "site-outpost";
    case TypeNav::SpaceInstallation:                    return "site-space-installation";
    case TypeNav::SpaceConstrDepot:                     return "site-construction";
    case TypeNav::Megaship:
    case TypeNav::StationMegaShip:                      return "site-megaship";
    case TypeNav::FleetCarrier:                         return "site-carrier";
    case TypeNav::SquadronCarrier:  icon_scale = 200;   return "site-carrier";
    case TypeNav::ColonisationShip: icon_scale = 200;   return "site-colonization-ship";
    case TypeNav::AnonMegaship:                         return "site-megaship";
    case TypeNav::PlanetaryThing:   break;
    case TypeNav::PlanetaryPort:    icon_scale = 200;   return "site-port";
    case TypeNav::EngineerPort:     icon_scale = 200;   return "site-engineer";
    case TypeNav::Settlement:                           return "site-settlement";
    case TypeNav::PlanetaryInstallation:                return "site-planetary-installation";
    case TypeNav::PlanetaryConstrDepot:                 return "site-construction";
    }
    return "body-unknown";
}

EntityDialog::EntityDialog(EntityCtrl *ctrl)
    : ctrl(ctrl)
{
    setup.dialogId = IDD_EDIT_SYSTEM_ENTRY;
    on_message(WM_INITDIALOG, [this](wl::params p) -> INT_PTR {
        initialize();
        return 0;
    });
    on_message(WM_DPICHANGED, [this](wl::params params) {
        relayout();
        return 0;
    });
    on_message(WM_SIZE, [this](wl::params params) {
        relayout();
        return 0;
    });
    on_command(ID_SAVE, [this](wl::params params) {
        on_save();
        return 0;
    });
    on_command(ID_DELETE, [this](wl::params params) {
        this->ctrl->deleted = true;
        EndDialog(hwnd(), IDOK);
        return 0;
    });

    typeNavEntries = {
            {TypeNav::Other, pgettext("TypeNav","Other")},
            {TypeNav::Body, pgettext("TypeNav","Body")},
            {TypeNav::Barycenter, pgettext("TypeNav","Barycenter")},
            {TypeNav::Ring, pgettext("TypeNav","Ring")},
            {TypeNav::AsteroidCluster, pgettext("TypeNav","Asteroid Cluster")},
            {TypeNav::Star, pgettext("TypeNav","Star")},
            {TypeNav::Planet, pgettext("TypeNav","Planet")},
            {TypeNav::NavBeacon, pgettext("TypeNav","Navigation Beacon")},
            {TypeNav::TouristBeacon, pgettext("TypeNav","Tourist Beacon")},
            {TypeNav::AnySite, pgettext("TypeNav","Unspecified Site")},
            {TypeNav::SpaceStation, pgettext("TypeNav","Unspecified Station")},
            {TypeNav::Orbis, pgettext("TypeNav","Orbis")},
            {TypeNav::Ocellus, pgettext("TypeNav","Ocellus")},
            {TypeNav::Dodec, pgettext("TypeNav","Dodec")},
            {TypeNav::Coriolis, pgettext("TypeNav","Coriolis")},
            {TypeNav::AsteroidBase, pgettext("TypeNav","Asteroid Base")},
            {TypeNav::SpaceOutpost, pgettext("TypeNav","Space Outpost")},
            {TypeNav::SpaceInstallation, pgettext("TypeNav","Space Installation")},
            {TypeNav::SpaceConstrDepot, pgettext("TypeNav","Space Construction Depot")},
            {TypeNav::Megaship, pgettext("TypeNav","Megaship")},
            {TypeNav::StationMegaShip, pgettext("TypeNav","Station Megaship")},
            {TypeNav::FleetCarrier, pgettext("TypeNav","Fleet Carrier")},
            {TypeNav::SquadronCarrier, pgettext("TypeNav","Squadron Carrier")},
            {TypeNav::ColonisationShip, pgettext("TypeNav","Colonisation Ship")},
            {TypeNav::AnonMegaship, pgettext("TypeNav","Anonymouse Megaship")},
            {TypeNav::PlanetaryThing, pgettext("TypeNav","Unspecified Port")},
            {TypeNav::PlanetaryPort, pgettext("TypeNav","Planetary Port")},
            {TypeNav::EngineerPort, pgettext("TypeNav","Engineer Port")},
            {TypeNav::Settlement, pgettext("TypeNav","Settlement")},
            {TypeNav::PlanetaryInstallation, pgettext("TypeNav","Planetary Installation")},
            {TypeNav::PlanetaryConstrDepot, pgettext("TypeNav","Planetary Construction Depot")},
    };
    for (auto& c : ctrl->ui->controls) {
        if (isBody(c->entity->type))
            parentEntries.emplace_back(c.get());
    }
}

void EntityDialog::initialize() {
    //SetDialogDpiChangeBehavior(hwnd(), DDC_DISABLE_CONTROL_RELAYOUT, DDC_DISABLE_CONTROL_RELAYOUT);

    lbl_name.assign(hwnd(), IDC_STATIC_NAME);
    txt_name.assign(hwnd(), IDC_NAME);

    lbl_type.assign(hwnd(), IDC_STATIC_TYPE);
    cbx_type.assign(hwnd(), IDC_COMBO_TYPE);

    lbl_parent.assign(hwnd(), IDC_STATIC_PARENT);
    cbx_parent.assign(hwnd(), IDC_COMBO_PARENT);

    txt_info.assign(hwnd(), IDC_EDIT_INFO);

    btn_save.create(hwnd(), ID_SAVE, "icon-save", LO_ICN_S, {0, 0}, {24,24});
    btn_del.create(hwnd(), ID_DELETE, "icon-del", LO_ICN_S, {30, 0}, {24,24});

    auto& entity = ctrl->entity;
    std::string name = entity->name;
    if (!entity->getLocalisedName().empty())
        name = entity->getLocalisedName();
    else
        name = entity->name;
    if (auto ss = ctrl->ui->currStarSystem.get()) {
        if (entity->type == TypeNav::Planet) {
            if (name.starts_with(ss->systemName))
                name = name.substr(ss->systemName.size() + 1);
        }
    }
    std::wstring wname = toUtf16(name);
    txt_name.set_text(wname.c_str());

    int select_index = -1;
    int index = 0;
    for (auto type : typeNavEntries) {
        const char* nm = gettext(type.second.c_str());
        if (type.second == nm)
            nm = type.second.data() + 1 + type.second.find('\4');
        cbx_type.add({toUtf16(nm).c_str()});
        if (type.first == ctrl->entity->type)
            select_index = index;
        index += 1;
    }
    cbx_type.select(select_index);

    select_index = -1;
    index = 0;
    for (auto c : parentEntries) {
        cbx_parent.add({toUtf16(c->entity_name).c_str()});
        if (c->entity->bodyId.has_value() && c->entity->bodyId == ctrl->entity->parentBodyId)
            select_index = index;
        index += 1;
    }
    cbx_parent.select(select_index);

    std::string info;
    {
        auto& ss = ctrl->ui->currStarSystem;
        if (entity->type == TypeNav::Star) {
            info += std::format("System updated: {}\r\n", formatTimestampHuman(ss->updated_at));
            info += std::format("System at EDDN: {}\r\n", formatTimestampHuman(ss->eddn_updated_at));

            auto& ss_ext = ss->ext;
            if (ss_ext.bodyCount > 0) {
                int known_bodies = ss->countEntities([](auto&b){
                    return b->type == TypeNav::Star || b->type == TypeNav::Planet;
                });
                if (known_bodies >= ss_ext.bodyCount)
                    info += std::format("Total bodies: {} (scan complete)\r\n", ss_ext.bodyCount);
                else
                    info += std::format("Known bodies: {} (out of total {})\r\n", known_bodies, ss_ext.bodyCount);
            } else {
                info += std::format("Total bodies not known (system not scanned)\r\n");
            }
            if (ss_ext.population) {
                info += "Population: " + formatIntWithSeparators(ss_ext.population) + "\r\n";
            }
            if (ss_ext.security)
                info += std::format("Security: {}\r\n", ss_ext.security.sv());
            if (ss_ext.allegiance)
                info += std::format("Allegiance: {}\r\n", ss_ext.allegiance.sv());
            if (ss_ext.government)
                info += std::format("Government: {}\r\n", ss_ext.government.sv());
            if (ss_ext.primaryEconomy)
                info += std::format("Primary economy: {}\r\n", ss_ext.primaryEconomy.sv());
            if (ss_ext.secondaryEconomy)
                info += std::format("Secondary economy: {}\r\n", ss_ext.secondaryEconomy.sv());
        }
        if (*entity->updated) {
            info += std::format("Body updated: {}\r\n", formatTimestampHuman(entity->updated));
            info += "\r\n";
        }
        else if (entity->type == TypeNav::Star) {
            info += "\r\n";
        }
    }
    if (entity->type == TypeNav::Star) {
        info += std::format("Star (body id {}):\r\n", entity->bodyId.val);
        auto* ext = entity->getStarData();
        if (ext->mainStar.has_value() && ext->mainStar.value())
            info += std::format("Main Star\r\n");
        if (ext->subType)
            info += std::format("Star type: {}\r\n", ext->subType.sv());
        if (ext->subClass >= 0)
            info += std::format("SubClass: {}\r\n", ext->subClass);
        if (ext->luminosity.has_value())
            info += std::format("Luminosity: {}\r\n", ext->luminosity.sv());
        if (ext->age)
            info += std::format("Age: {} mln years\r\n", ext->age);
        if (ext->solarMasses.has_value())
            info += std::format("Solar masses: {}\r\n", ext->solarMasses.value());
        if (ext->absoluteMagnitude.has_value())
            info += std::format("Absolute magnitude: {}\r\n", ext->absoluteMagnitude.value());
        info += "\r\n";
    }
    if (entity->type == TypeNav::Planet) {
        info += std::format("Planet (body id {})\r\n", entity->bodyId.val);
        auto* ext = entity->getPlanetData();
        if (ext->subType)
            info += std::format("Planet type: {}\r\n", ext->subType.sv());
        if (ext->isLandable.has_value() && ext->isLandable.value())
            info += std::format("Landable\r\n");
        if (ext->volcanismType.has_value())
            info += std::format("Volcanism: {}\r\n", ext->volcanismType.sv());
        if (ext->atmosphereType.has_value())
            info += std::format("Atmosphere: {}\r\n", ext->atmosphereType.sv());
        if (ext->terraformingState.has_value())
            info += std::format("Terraforming: {}\r\n", ext->terraformingState.value());
        if (ext->reserveLevel.has_value())
            info += std::format("Reserve level: {}\r\n", ext->reserveLevel.value());
        if (ext->earthMasses.has_value())
            info += std::format("Earth Masses: {}\r\n", ext->earthMasses.value());
        if (ext->surfaceGravity.has_value())
            info += std::format("Surface gravity: {}\r\n", ext->surfaceGravity.value());
        if (ext->surfacePressure.has_value())
            info += std::format("Surface pressure: {}\r\n", ext->surfacePressure.value());
        info += "\r\n";
    }
    if (isSignal(entity->type)) {
        info += std::format("Signal type: {}\r\n", toJsNavType(entity->type).sv());
        if (!entity->name.empty())
            info += std::format("Signal name: {}\r\n", entity->name);
        if (!entity->getLocalisedName().empty())
            info += std::format("Signal name: {}\r\n", entity->getLocalisedName());
    }
    if (isBody(entity->type)) {
        if (!(entity->type == TypeNav::Star || entity->type == TypeNav::Planet)) {
            info += std::format("{} (body id {})\r\n", toJsNavType(entity->type).sv(), entity->bodyId.val);
        }
        auto* ext = entity->getBodyData();
        //if (ext->subType && !(entity->type == TypeNav::Star || entity->type == TypeNav::Planet))
        //    info += std::format("Body type: {}\r\n", ext.subType.sv());
        if (ext->tidalLock.has_value() && ext->tidalLock.value())
            info += std::format("Tidally Locked\r\n");
        if (ext->radius.has_value() && ext->radius.value() > 0) {
            if (entity->type == TypeNav::Star)
                info += std::format("Radius: {}km ({:.3} of Sol)\r\n", (int)ext->radius.value(), ext->radius.value() / 696134.);
            else if (entity->type == TypeNav::Planet)
                info += std::format("Radius: {}km ({:.3} of Earth)\r\n", (int)ext->radius.value(), ext->radius.value() / 6371.);
            else
                info += std::format("Radius: {}km\r\n", (int)ext->radius.value());
        }
        if (ext->distanceToArrival.has_value() && ext->distanceToArrival.value() > 0)
            info += std::format("Distance To Arrival: {}ly\r\n", ext->distanceToArrival.value());
        if (ext->rotationalPeriod.has_value())
            info += std::format("Rotational Period: {}\r\n", ext->rotationalPeriod.value());
        if (ext->orbitalPeriod.has_value())
            info += std::format("Orbital Period: {}\r\n", ext->orbitalPeriod.value());
        if (ext->semiMajorAxis.has_value())
            info += std::format("SemiMajor Axis: {}\r\n", ext->semiMajorAxis.value());
        if (ext->orbitalEccentricity.has_value())
            info += std::format("Orbital Eccentricity: {}\r\n", ext->orbitalEccentricity.value());
        if (ext->orbitalInclination.has_value())
            info += std::format("Orbital Inclination: {}\r\n", ext->orbitalInclination.value());
        if (ext->argOfPeriapsis.has_value())
            info += std::format("Arg Of Periapsis: {}\r\n", ext->argOfPeriapsis.value());
        if (ext->meanAnomaly.has_value())
            info += std::format("Mean Anomaly: {}\r\n", ext->meanAnomaly.value());
        if (ext->ascendingNode.has_value())
            info += std::format("Ascending Node: {}\r\n", ext->ascendingNode.value());
        if (ext->surfaceTemperature.has_value())
            info += std::format("Surface Temperature: {}\r\n", ext->surfaceTemperature.value());
        if (ext->axialTilt.has_value())
            info += std::format("Axial Tilt: {}\r\n", ext->axialTilt.value());
    }
    if (isAnySite(entity->type)) {
        info += toJsNavType(entity->type).sv();
        if (entity->bodyId.has_value())
            info += std::format(" (body id {})\r\n", entity->bodyId.val);
        else
            info += "\r\n";
        if (!entity->parentBodyId.has_value()) {
            info += std::format("Parent body not known\r\n");
        } else {
            auto& ss = ctrl->ui->currStarSystem;
            auto body = ss->getBodyById(entity->parentBodyId);
            if (!body)
                info += std::format("Bad patent body id: {}\r\n", entity->parentBodyId.val);
            else if (isPlanetarySite(entity->type))
                info += std::format("On planet: {} (id {})\r\n", body->name, entity->parentBodyId.val);
            else
                info += std::format("On orbit of: {} (id {})\r\n", body->name, entity->parentBodyId.val);
        }
        info += "\r\n";

        auto* ext = entity->getStationData();
        if (ext->distanceToArrival.has_value() && ext->distanceToArrival.value() > 0)
            info += std::format("Distance To Arrival: {}ly\r\n", ext->distanceToArrival.value());
        if (!ext->landingPads.empty())
            info += std::format("Landing pads: large {}, medium {}, small {}\r\n",
                                ext->landingPads.large, ext->landingPads.medium, ext->landingPads.small);
        if (ext->latitude.has_value())
            info += std::format("Latitude: {}º\r\n", ext->latitude.value());
        if (ext->longitude.has_value())
            info += std::format("Longitude: {}º\r\n", ext->longitude.value());
        if (!ext->controllingFaction.empty())
            info += std::format("Faction: {}\r\n", ext->controllingFaction.sv());
        if (ext->allegiance.has_value())
            info += std::format("Allegiance: {}\r\n", ext->allegiance.sv());
        if (ext->government.has_value())
            info += std::format("Government: {}\r\n", ext->government.sv());
        if (ext->state.has_value())
            info += std::format("Station State: {}\r\n", ext->state.sv());
        if (ext->carrierDockingAccess.has_value())
            info += std::format("Carrier docking access: {}\r\n", ext->carrierDockingAccess.sv());
        if (ext->primaryEconomy.has_value())
            info += std::format("Station economy: {}\r\n", ext->primaryEconomy.sv());
        if (!ext->economies.empty()) {
            info += std::format("Economies:\r\n");
            for (auto& [e,p] : ext->economies) {
                info += std::format("\t{}: {}%\r\n", e.sv(), int(p*100));
            }
        }
    }

    txt_info.set_text(toUtf16(info));

    relayout();
}

void EntityDialog::relayout() {
    UILayout lo(hwnd());
    loCreateFont(font, lo.uiDpi, lo.uiPercent);

    lo.wpi = BeginDeferWindowPos(20);

    int x0 = lo.left + lo.border;
    int x1 = x0 + lo.txt20w;
    int y = lo.top + lo.border;
    int w0 = lo.txt20w;
    int w1 = lo.width - w0 - 2*lo.border;

    font.set_on(lbl_name);
    font.set_on(txt_name);
    font.set_on(lbl_type);
    font.set_on(cbx_type);
    font.set_on(lbl_parent);
    font.set_on(cbx_parent);
    font.set_on(txt_info);
    btn_save.set_icon_size(lo.icsz);
    btn_del.set_icon_size(lo.icsz);

    lo.wpi = DeferWindowPos(lo.wpi, lbl_name.hwnd(), NULL, x0, y, w0, lo.vrow, SWP_NOZORDER);
    lo.wpi = DeferWindowPos(lo.wpi, txt_name.hwnd(), NULL, x1, y, w1, lo.vrow, SWP_NOZORDER);
    y += lo.vrow + lo.xgap;

    lo.wpi = DeferWindowPos(lo.wpi, lbl_type.hwnd(), NULL, x0, y, w0, lo.vrow, SWP_NOZORDER);
    lo.wpi = DeferWindowPos(lo.wpi, cbx_type.hwnd(), NULL, x1, y, w1, lo.vrow, SWP_NOZORDER);
    y += lo.vrow + lo.xgap;

    lo.wpi = DeferWindowPos(lo.wpi, lbl_parent.hwnd(), NULL, x0, y, w0, lo.vrow, SWP_NOZORDER);
    lo.wpi = DeferWindowPos(lo.wpi, cbx_parent.hwnd(), NULL, x1, y, w1, lo.vrow, SWP_NOZORDER);
    y += lo.vrow + lo.xgap;

    int x = lo.left + lo.border;
    int info_h = lo.height - 2*lo.border - 4*(lo.vrow + lo.xgap);
    lo.wpi = DeferWindowPos(lo.wpi, txt_info.hwnd(), NULL, x, y, w0+w1, info_h, SWP_NOZORDER);

    y = lo.top + lo.height - lo.border - lo.vrow;
    lo.wpi = DeferWindowPos(lo.wpi, btn_save.hwnd(), NULL, x, y, lo.vrow, lo.vrow, SWP_NOZORDER);
    x = lo.left + lo.width - lo.border - lo.vrow;
    lo.wpi = DeferWindowPos(lo.wpi, btn_del.hwnd(), NULL, x, y, lo.vrow, lo.vrow, SWP_NOZORDER);

    EndDeferWindowPos(lo.wpi);
}

void EntityDialog::on_save() {
    {
        TypeNav tp = TypeNav::Other;
        auto t_idx = cbx_type.get_selected_index();
        if (t_idx >= 0 && t_idx < typeNavEntries.size())
            tp = typeNavEntries[t_idx].first;
        if (tp != ctrl->entity->type) {
            ctrl->ui->currStarSystem->checkTypeAndName(ctrl->entity, tp, ctrl->entity->name, ctrl->entity->getLocalisedName(),
                                                       {.ts=Timestamp::clock::now(), .manual=true});
            ctrl->ui->currStarSystem->needBlobSave = true;
            ctrl->icon_site.set_icon(ctrl->icon_name());
            UILayout lo(ctrl->ui->hwnd());
            ctrl->icon_site.set_icon_size(lo.vrow * ctrl->icon_scale / 100);
        }
    }

    {
        body_id_t parentBodyId;
        auto p_idx = cbx_parent.get_selected_index();
        if (p_idx >= 0 && p_idx < parentEntries.size())
            parentBodyId = parentEntries[p_idx]->entity->bodyId;
        if (parentBodyId != ctrl->entity->parentBodyId) {
            ctrl->entity->parentBodyId = parentBodyId;
            ctrl->ui->currStarSystem->needBlobSave = true;
            ctrl->ui->sort_controls();
            ctrl->ui->relayout();
        }
    }

    EndDialog(hwnd(), IDOK);
}
