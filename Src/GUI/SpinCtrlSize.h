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

#ifndef __SPIN_CTRL_SIZE_H__
#define __SPIN_CTRL_SIZE_H__

#include <wx/gdicmn.h>

namespace AriaMaestosa
{
    /**
      * @ingroup gui
      * @brief  get the size to pass to the constructor of a wxSpinCtrl
      * @param  preferredWidth  compact width to use where the platform allows it
      *
      * GTK3 places the - and + buttons side by side, so the minimum width of a spin control depends on
      * the theme and is far larger than on other platforms. Forcing a smaller width makes GTK print
      * "gtk_box_gadget_distribute: assertion 'size >= 0' failed in GtkSpinButton" on every redraw, so
      * there the control must be left to choose its own size.
      */
    inline wxSize getSpinCtrlSize(int preferredWidth)
    {
#ifdef __WXGTK3__
        (void)preferredWidth;
        return wxDefaultSize;
#else
        return wxSize(preferredWidth, -1);
#endif
    }
}

#endif
