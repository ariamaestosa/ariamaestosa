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


#ifndef __MOVE_CONTROL_EVENTS_H__
#define __MOVE_CONTROL_EVENTS_H__

#include "Actions/EditAction.h"
#include "Actions/ControlEventUtils.h"

namespace AriaMaestosa
{
    namespace Action
    {
        /**
          * @brief Shifts the events of one controller lying in a tick range, in time and/or in value.
          *
          * Events of the same controller that were already at the destination (and are not themselves
          * being moved) are overwritten, as the curve being moved takes their place.
          *
          * @ingroup actions
          */
        class MoveControlEvents : public SingleTrackAction
        {
            int       m_controller;
            int       m_from_tick, m_to_tick;
            int       m_tick_delta;
            wxFloat64 m_value_delta;
            
            ControlEventSnapshot m_snapshot;
            
        public:
            
            /**
              * @param controller  ID of the controller whose events to move
              * @param fromTick    start of the range of events to move (inclusive)
              * @param toTick      end of the range of events to move (inclusive)
              * @param tickDelta   how many ticks to move the events by (negative moves them earlier)
              * @param valueDelta  how much to add to the (Aria, i.e. 127 - midi) value of events; values are
              *                    clamped to [0, 127]. Ignored for lyrics and instrument changes.
              */
            MoveControlEvents(const int controller, const int fromTick, const int toTick,
                              const int tickDelta, const wxFloat64 valueDelta);
            virtual ~MoveControlEvents() {}
            
            /** @return whether a range starting at 'fromTick' can be moved by 'tickDelta' */
            static bool canMove(const int fromTick, const int tickDelta) { return fromTick + tickDelta >= 0; }
            
            void perform();
            void undo();
        };
    }
}

#endif
