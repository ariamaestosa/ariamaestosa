/*
 This program is free software; you can redistribute it and/or modify
 it under the terms of the GNU General Public License as published by
 the Free Software Foundation; either version 2 of the License, or
 (at your option) any later version.
 
 This program is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 GNU General Public License for more details.
 
 You should have received a copy of the GNU General Public License along
 with this program; if not, write to the Free Software Foundation, Inc.,
 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */


#ifndef __EDIT_SHORTCUTS_H__
#define __EDIT_SHORTCUTS_H__

/**
  * @brief Keyboard shortcuts of the Edit menu, in wx menu accelerator syntax.
  *
  * Plain shortcuts act on notes. Shift shortcuts act on the control events of the current track
  * (Shift is also the selection modifier in the controller editor), whichever editor the mouse is over.
  * Kept in one place so that a unit test can check the scheme and the absence of clashes.
  */
namespace AriaMaestosa
{
    namespace EditShortcuts
    {
        const char* const UNDO                    = "Ctrl-Z";
        
        const char* const COPY                    = "Ctrl-C";
        const char* const PASTE                   = "Ctrl-V";
        const char* const PASTE_AT_CURSOR         = "Ctrl-Alt-V";
        
        const char* const COPY_CONTROL_EVENTS     = "Ctrl-Shift-C";
        const char* const PASTE_CONTROL_EVENTS    = "Ctrl-Shift-V";
        
        const char* const SELECT_ALL              = "Ctrl-A";
        const char* const SELECT_ALL_CONTROL_EVENTS = "Ctrl-Shift-A";
        const char* const SELECT_NONE             = "Ctrl-Alt-A";
        const char* const SELECT_CUSTOM           = "Ctrl-F";
        
        const char* const SCROLL_NOTES_INTO_VIEW  = "Ctrl-K";
        
        /** Every shortcut above, for checks */
        const char* const ALL[] =
        {
            UNDO, COPY, PASTE, PASTE_AT_CURSOR, COPY_CONTROL_EVENTS, PASTE_CONTROL_EVENTS,
            SELECT_ALL, SELECT_ALL_CONTROL_EVENTS, SELECT_NONE, SELECT_CUSTOM, SCROLL_NOTES_INTO_VIEW
        };
        const int ALL_COUNT = sizeof(ALL) / sizeof(ALL[0]);
    }
}

#endif
