/* See LICENSE file for copyright and license details. */
#include <X11/XF86keysym.h>
#include "movestack.c"

/* appearance */
static const unsigned int borderpx  = 3;        /* border pixel of windows */
static const unsigned int snap      = 32;       /* snap pixel */
static const unsigned int systraypinning = 0;   /* 0: sloppy systray follows selected monitor, >0: pin systray to monitor X */
static const unsigned int systrayonleft = 0;    /* 0: systray in the right corner, >0: systray on left of status text */
static const unsigned int systrayspacing = 2;   /* systray spacing */
static const int systraypinningfailfirst = 1;   /* 1: if pinning fails, display systray on the first monitor, False: display systray on the last monitor*/
static const int showsystray        = 1;        /* 0 means no systray */
static const int showbar            = 1;        /* 0 means no bar */
static const int topbar             = 1;        /* 0 means bottom bar */
static const char *fonts[]          = { "UbuntuMono Nerd Font:size=14" };
static const char dmenufont[]       = "UbuntuMono Nerd Font:size=14";
static const char col_bg[]     = "#282a36";
static const char col_fg[]     = "#f8f8f2";
static const char col_black[]  = "#000000";
static const char col_gray[]   = "#44475a";
static const char col_blue[]   = "#6272a4";
static const char col_cyan[]   = "#8be9fd";
static const char col_green[]  = "#50fa7b";
static const char col_orange[] = "#ffb86c";
static const char col_pink[]   = "#ff79c6";
static const char col_purple[] = "#bd93f9";
static const char col_red[]    = "#ff5555";
static const char col_yellow[] = "#f1fa8c";

static const char *colors[][3]      = {
	/*               fg         bg         border   */
	[SchemeNorm] = { col_fg, col_bg, col_pink },
	[SchemeSel]  = { col_bg, col_purple, col_cyan  },
};

/* tagging */
static const char *tags[] = { "", "󰖟", "", "", "", "󰈙", "", "󰎆", "󰻂" };

static const Rule rules[] = {
	/* xprop(1):
	 *	WM_CLASS(STRING) = instance, class
	 *	WM_NAME(STRING) = title
	 */
	/* class              instance    title       tags mask     isfloating   monitor */
	{ "Firefox",                 NULL,       NULL,       0,            0,           -1 },
	{ "Blueman-manager",         NULL,       NULL,       0,            1,           -1 },
    { "mGBA",                    NULL,       NULL,       1 << 4,       1,           -1 },
    { "melonDS",                 NULL,       NULL,       1 << 4,       1,           -1 },
    { "dolphin-emu",             NULL,       NULL,       1 << 4,       0,           -1 },
    { "Azahar",                  NULL,       NULL,       1 << 4,       1,           -1 },
    { "Lutris",                  NULL,       NULL,       1 << 4,       0,           -1 },
    { "obs",                     NULL,       NULL,       1 << 8,       0,           -1 },
    { "qutebrowser",             NULL,       NULL,       1 << 1,       0,           -1 },
    { "com.github.geigi.cozy",   NULL,       NULL,       1 << 7,       0,           -1 },
    { "mpv",                     NULL,       NULL,       1 << 6,       1,           -1 },
    { "Gimp",                    NULL,       NULL,       1 << 3,       0,           -1 },
    { "libreoffice-startcenter", NULL,       NULL,       1 << 5,       0,           -1 },
    { "libreoffice-calc",        NULL,       NULL,       1 << 5,       0,           -1 },
    { "libreoffice-writer",      NULL,       NULL,       1 << 5,       0,           -1 },
    { "libreoffice-impress",     NULL,       NULL,       1 << 5,       0,           -1 },
    { "libreoffice-draw",        NULL,       NULL,       1 << 5,       0,           -1 },
    { "libreoffice-math",        NULL,       NULL,       1 << 5,       0,           -1 },
    { "libreoffice-base",        NULL,       NULL,       1 << 5,       0,           -1 },
    { "openrct2",                NULL,       NULL,       1 << 4,       0,           -1 },
};

/* layout(s) */
static const float mfact     = 0.55; /* factor of master area size [0.05..0.95] */
static const int nmaster     = 1;    /* number of clients in master area */
static const int resizehints = 1;    /* 1 means respect size hints in tiled resizals */
static const int lockfullscreen = 1; /* 1 will force focus on the fullscreen window */
static const int refreshrate = 120;  /* refresh rate (per second) for client move/resize */

#include "fibonacci.c"
static const Layout layouts[] = {
	/* symbol     arrange function */
	{ "[]=",      tile },    /* first entry is default */
	{ "><>",      NULL },    /* no layout function means floating behavior */
	{ "[M]",      monocle },
 	{ "[@]",      spiral },
 	{ "[\\]",      dwindle },
    { "|M|",      centeredmaster },
    { ">M>",      centeredfloatingmaster },
    { "TTT",      bstack },
    { "===",      bstackhoriz },
};

/* key definitions */
#define MODKEY Mod4Mask
#define TAGKEYS(KEY,TAG) \
	{ MODKEY,                       KEY,      view,           {.ui = 1 << TAG} }, \
	{ MODKEY|ControlMask,           KEY,      toggleview,     {.ui = 1 << TAG} }, \
	{ MODKEY|ShiftMask,             KEY,      tag,            {.ui = 1 << TAG} }, \
	{ MODKEY|ControlMask|ShiftMask, KEY,      toggletag,      {.ui = 1 << TAG} },

/* helper for spawning shell commands in the pre dwm-5.0 fashion */
#define SHCMD(cmd) { .v = (const char*[]){ "/bin/sh", "-c", cmd, NULL } }

/* commands */
static char dmenumon[2] = "0"; /* component of dmenucmd, manipulated in spawn() */
static const char *dmenucmd[] = { "dmenu_run", "-m", dmenumon, "-fn", dmenufont, "-nb", col_bg, "-nf", col_fg, "-sb", col_purple, "-sf", col_bg, NULL };
static const char *termcmd[]  = { "kitty", NULL };
static const char *filecmd[]  = { "pcmanfm", NULL };
static const char *browscmd[]  = { "qutebrowser", NULL };
static const char *sessioncmd[]  = { "dmenu-session", NULL };
static const char *lockcmd[] = {"slock", NULL };
static const char *brup[]   = { "brightnessctl", "set", "+10%", NULL };
static const char *brdown[] = { "brightnessctl", "set", "10%-", NULL };
static const char *volupcmd[]   = { "pamixer", "--increase", "5", NULL };
static const char *voldowncmd[] = { "pamixer", "--decrease", "5", NULL };
static const char *volmutecmd[] = { "pamixer", "--toggle-mute", NULL };

static const Key keys[] = {
	/* modifier                     key        function        argument */
    { MODKEY,                       XK_Return, spawn,          {.v = termcmd } },
	{ MODKEY|ShiftMask,             XK_Return, spawn,          {.v = dmenucmd } },
	{ MODKEY|ShiftMask, 		    XK_Escape, spawn, 	       {.v = sessioncmd } },
	{ MODKEY, 	            	    XK_p,      spawn, 	       {.v = filecmd } },
	{ MODKEY,            		    XK_b,      spawn, 	       {.v = browscmd } },
    { MODKEY,                       XK_End,    spawn,          {.v = lockcmd } },
    { MODKEY|ShiftMask,             XK_b,      togglebar,      {0} },
	{ MODKEY,                       XK_j,      focusstack,     {.i = +1 } },
	{ MODKEY,                       XK_k,      focusstack,     {.i = -1 } },
	{ MODKEY,                       XK_i,      incnmaster,     {.i = +1 } },
	{ MODKEY,                       XK_d,      incnmaster,     {.i = -1 } },
	{ MODKEY,                       XK_h,      setmfact,       {.f = -0.05} },
	{ MODKEY,                       XK_l,      setmfact,       {.f = +0.05} },
	{ MODKEY,                       XK_z,      zoom,           {0} },
    { MODKEY|ShiftMask,             XK_j,      movestack,      {.i = +1 } },
    { MODKEY|ShiftMask,             XK_k,      movestack,      {.i = -1 } },
	{ MODKEY,                       XK_Tab,    view,           {0} },
	{ MODKEY|ShiftMask,             XK_c,      killclient,     {0} },
	{ MODKEY,                       XK_t,      setlayout,      {.v = &layouts[0]} },
	{ MODKEY,                       XK_f,      setlayout,      {.v = &layouts[1]} },
	{ MODKEY,                       XK_m,      setlayout,      {.v = &layouts[2]} },
    { MODKEY,                       XK_r,      setlayout,      {.v = &layouts[3]} },
    { MODKEY|ShiftMask,             XK_r,      setlayout,      {.v = &layouts[4]} },
    { MODKEY,                       XK_u,      setlayout,      {.v = &layouts[5]} },
    { MODKEY|ShiftMask,             XK_u,      setlayout,      {.v = &layouts[6]} },
    { MODKEY,                       XK_o,      setlayout,      {.v = &layouts[7]} },
    { MODKEY|ShiftMask,             XK_o,      setlayout,      {.v = &layouts[8]} },
    { MODKEY,                       XK_space,  setlayout,      {0} },
	{ MODKEY|ShiftMask,             XK_space,  togglefloating, {0} },
	{ MODKEY,                       XK_0,      view,           {.ui = ~0 } },
	{ MODKEY|ShiftMask,             XK_0,      tag,            {.ui = ~0 } },
	{ MODKEY,                       XK_comma,  focusmon,       {.i = -1 } },
	{ MODKEY,                       XK_period, focusmon,       {.i = +1 } },
	{ MODKEY|ShiftMask,             XK_comma,  tagmon,         {.i = -1 } },
	{ MODKEY|ShiftMask,             XK_period, tagmon,         {.i = +1 } },
    /* Flameshot keybinds */
    { MODKEY,              XK_Print,   spawn, SHCMD("flameshot gui") },        /* Open flameshot GUI */
    { 0,                   XK_Print,   spawn, SHCMD("flameshot full -p ~/Pictures/Screenshots") }, /* Fullscreen screenshot */
    { ShiftMask,           XK_Print,   spawn, SHCMD("flameshot screen -p ~/Pictures/Screenshots") }, /* Current screen */
    { ControlMask,         XK_Print,   spawn, SHCMD("flameshot gui -c") },     /* Copy to clipboard */
	TAGKEYS(                        XK_1,                      0)
	TAGKEYS(                        XK_2,                      1)
	TAGKEYS(                        XK_3,                      2)
	TAGKEYS(                        XK_4,                      3)
	TAGKEYS(                        XK_5,                      4)
	TAGKEYS(                        XK_6,                      5)
	TAGKEYS(                        XK_7,                      6)
	TAGKEYS(                        XK_8,                      7)
	TAGKEYS(                        XK_9,                      8)
	{ MODKEY|ShiftMask,             XK_q,      quit,           {0} },
    { 0, XF86XK_MonBrightnessUp,   spawn, {.v = brup   } },
    { 0, XF86XK_MonBrightnessDown, spawn, {.v = brdown } },
    { 0, XF86XK_AudioLowerVolume, spawn, {.v = voldowncmd } },
    { 0, XF86XK_AudioRaiseVolume, spawn, {.v = volupcmd } },
    { 0, XF86XK_AudioMute,        spawn, {.v = volmutecmd } },
};

/* button definitions */
/* click can be ClkTagBar, ClkLtSymbol, ClkStatusText, ClkWinTitle, ClkClientWin, or ClkRootWin */
static const Button buttons[] = {
	/* click                event mask      button          function        argument */
	{ ClkLtSymbol,          0,              Button1,        setlayout,      {0} },
	{ ClkLtSymbol,          0,              Button3,        setlayout,      {.v = &layouts[2]} },
	{ ClkWinTitle,          0,              Button2,        zoom,           {0} },
	{ ClkStatusText,        0,              Button2,        spawn,          {.v = termcmd } },
	{ ClkClientWin,         MODKEY,         Button1,        movemouse,      {0} },
	{ ClkClientWin,         MODKEY,         Button2,        togglefloating, {0} },
	{ ClkClientWin,         MODKEY,         Button3,        resizemouse,    {0} },
	{ ClkTagBar,            0,              Button1,        view,           {0} },
	{ ClkTagBar,            0,              Button3,        toggleview,     {0} },
	{ ClkTagBar,            MODKEY,         Button1,        tag,            {0} },
	{ ClkTagBar,            MODKEY,         Button3,        toggletag,      {0} },
};

