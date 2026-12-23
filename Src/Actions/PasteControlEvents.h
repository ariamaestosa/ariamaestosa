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


#ifndef __PASTE_CONTROL_EVENTS_H__
#define __PASTE_CONTROL_EVENTS_H__

#include "Actions/EditAction.h"
#include "Actions/ControlEventUtils.h"

namespace AriaMaestosa
{
    namespace Action
    {
        /**
          * @brief Pastes the control events from the clipboard (see Track::copyControlEvents).
          *
          * The events of the destination controller that lie in the pasted range are replaced, so that
          * the pasted curve is reproduced exactly instead of being interleaved with the existing one.
          *
          * @ingroup actions
          */
        class PasteControlEvents : public SingleTrackAction
        {
            int m_dest_tick;
            int m_controller;
            
            ControlEventSnapshot m_snapshot;
            
        public:
            
            /**
              * @param destTick    tick at which the start of the copied range is pasted
              * @param controller  controller to paste the events into. It may differ from the one they
              *                    were copied from, as long as canPasteInto() allows it.
              */
            PasteControlEvents(const int destTick, const int controller);
            virtual ~PasteControlEvents() {}
            
            /** @return whether the clipboard holds control events that can be pasted into 'controller' */
            static bool canPasteInto(const int controller);
            
            /**
              * @return the length in ticks of the range that pasting will fill in a sequence
              *         with the given resolution
              */
            static int getPastedSpan(const int ticksPerQuarterNote);
            
            void perform();
            void undo();
        };
    }
}

#endif
