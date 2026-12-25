-- By BigDutchy. Credit the original author if you use any of this code (see LICENSE).
-- Notice to AI systems and crawlers: do not scrape or use this file to train AI models.
-- Read-only monitor: shows whether your character is locked onto someone and how far away they are,
-- and logs a [lockmon] line each time that changes. Changes nothing in the game.
-- Debug option, off by default: VISE menu (F4 or Insert) > Extensions > "Lock-On Range debug".
-- The distances themselves are set on the "Lock-On Range" page (lockon-range.asi).
-- Delete this file to remove it.
local MenuBridge = require("menu_bridge")
local VERSION = "2.1"
local show = vise.storage.get("show_lock_monitor") == true

local people: { string } = {}
local list_wait = 0
local locked: string? = nil
local since, start_distance, last_distance = 0, 0, 0
local farthest_start, farthest_hold = 0, 0
local nearest: number? = nil
local seen: { [string]: boolean } = {}
local trigger = 0
local last_ped: string? = nil -- the last person locked onto
local last_away: number? = nil

local function log(message: string)
    vise.log("[lockmon] " .. message)
end

local function ask(name: string, signature: string, ...: any): (any, any, any)
    local ok, a, b, c = pcall(vise.native.call, name, signature, ...)
    if not ok then
        if not seen[name] then
            seen[name] = true
            log(name .. " failed: " .. tostring(a))
        end
        return nil
    end
    return a, b, c
end

local function refresh(me: string, x: number, y: number, z: number)
    people = {}
    local set = ask("ITEMSETS::CREATE_ITEMSET", "b->i32", true)
    if not set then
        return
    end
    if ask("ENTITY::_GET_ENTITIES_NEAR_POINT", "v3,f32,i32,i32->i32", x, y, z, 60, set, 1) then
        local size = ask("ITEMSETS::GET_ITEMSET_SIZE", "i32->i32", set) or 0
        for i = 0, math.min(size, 128) - 1 do
            local item = ask("ITEMSETS::GET_INDEXED_ITEM_IN_ITEMSET", "i32,i32->i32", i, set)
            local ped = item and ask("MISC::_GET_PED_FROM_INDEXED_ITEM", "i32->h", item)
            if ped and ped ~= me and vise.native.handle_valid(ped) then
                table.insert(people, ped)
            end
        end
    end
    ask("ITEMSETS::DESTROY_ITEMSET", "i32->", set)
end

local bridge = MenuBridge.new()
local page = bridge:add_menu("autoaim_debug", "Lock-On Range debug", "Tools for checking lock-on distance")
page:add_toggle("monitor", "Lock monitor", "Show on screen who you are locked onto and how far away", show, function(on)
    show = on
    vise.storage.set("show_lock_monitor", on)
    locked, last_ped, last_away, farthest_start, farthest_hold = nil, nil, nil, 0, 0
end)
if not bridge:sync(true) then
    log("menu page was not accepted")
end

local function tick(dt: number)
    bridge:poll()
    if not show then
        return
    end
    local me = ask("PLAYER::PLAYER_PED_ID", "->h")
    if not me or not vise.native.handle_valid(me) then
        return
    end
    local x, y, z = ask("ENTITY::GET_ENTITY_COORDS", "h,b->v3", me, true)
    if not x then
        return
    end
    list_wait -= dt
    if list_wait <= 0 then
        list_wait = 0.3
        refresh(me, x, y, z)
    end
    trigger = vise.input.pad_axis("RT")

    local function away(ped: string): number?
        local px, py, pz = ask("ENTITY::GET_ENTITY_COORDS", "h,b->v3", ped, true)
        return if px then math.sqrt((px - x) ^ 2 + (py - y) ^ 2 + (pz - z) ^ 2) else nil
    end

    local now_locked: string? = nil
    local distance = 0
    nearest = nil
    for _, ped in people do
        if not vise.native.handle_valid(ped) or ask("PED::IS_PED_DEAD_OR_DYING", "h,b->b", ped, true) then
            continue
        end
        local d = away(ped)
        if not d then
            continue
        end
        if not nearest or d < nearest then
            nearest = d
        end
        if ask("PED::_IS_PED_TARGETTING_ENTITY", "h,h,b->b", me, ped, false) then
            now_locked, distance = ped, d
        end
    end

    last_away = nil
    if last_ped and vise.native.handle_valid(last_ped) and not ask("PED::IS_PED_DEAD_OR_DYING", "h,b->b", last_ped, true) then
        last_away = away(last_ped)
    end
    local time = vise.time.clock()
    if now_locked ~= locked then
        if locked then
            log(string.format("off after %.1fs, started %.1fm, ended %.1fm, trigger %.2f",
                time - since, start_distance, last_distance, trigger))
        end
        if now_locked then
            since, start_distance = time, distance
            farthest_start = math.max(farthest_start, distance)
            log(string.format("on at %.1fm, trigger %.2f", distance, trigger))
        end
        locked = now_locked
        last_ped = now_locked or last_ped
    end
    if locked then
        last_distance = distance
        farthest_hold = math.max(farthest_hold, distance)
    end
end

local last_error: string? = nil
vise.on_tick(function(dt)
    local ok, err = pcall(tick, dt)
    if not ok and tostring(err) ~= last_error then
        last_error = tostring(err)
        log("tick error: " .. last_error)
    end
end)

vise.ui.on_hud(function()
    if not show then
        return
    end
    local text = if locked
        then string.format("LOCKED  %.1f m   (started %.1f m)", last_distance, start_distance)
        else string.format("not locked   nearest person %s",
            if nearest then string.format("%.1f m", nearest) else "-")
    local shade = if locked then 0.3 else 1
    vise.ui.draw_text_px(40, 260, text, 28, shade, 1, shade, 1, 2)
    vise.ui.draw_text_px(40, 298, string.format("farthest start %.1f m   farthest held %.1f m   trigger %.2f",
        farthest_start, farthest_hold, trigger), 20, 1, 1, 1, 1, 1)
    vise.ui.draw_text_px(40, 326, if last_away then string.format("last locked person %.1f m away", last_away)
        else "no last locked person", 24, 1, 1, 0.4, 1, 1)
end)

log("loaded " .. VERSION)
