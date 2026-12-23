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


#ifndef __CONTROL_EVENT_UTILS_H__
#define __CONTROL_EVENT_UTILS_H__

#include "Midi/Track.h"
#include "ptr_vector.h"

namespace AriaMaestosa
{
    class ControllerEvent;
    class Sequence;
    
    namespace Action
    {
        /**
          * @brief Helpers shared by the actions that edit ranges of control events
          *        (PasteControlEvents, MoveControlEvents).
          *
          * Tempo and lyrics events are stored in the Sequence, other control events in the Track;
          * these helpers hide that difference.
          */
        namespace ControlEventUtils
        {
            /** @brief Families of controllers whose values have the same meaning */
            enum ControllerKind
            {
                KIND_CONTINUOUS, //!< regular controllers, pitch bend, bank select : value is 127 - [midi value]
                KIND_TEMPO,      //!< tempo pseudo-controller
                KIND_TEXT,       //!< lyrics; events have text, not a value
                KIND_INSTRUMENT  //!< instrument change; value is an instrument ID
            };
            
            ControllerKind getKind(const int controller);
            
            /** @return whether events copied from controller 'from' can be pasted into controller 'to' */
            bool canConvert(const int from, const int to);
            
            /** @return whether the value of events of this controller can be nudged up or down */
            bool hasAdjustableValue(const int controller);
            
            /** @brief Delete all events of 'controller' with tick in [fromTick, toTick] */
            void removeInRange(Track* track, Track::TrackVisitor* visitor, const int controller,
                               const int fromTick, const int toTick);
            
            /** @brief Insert an event at its proper place (in the track or the sequence). Takes ownership. */
            void insert(Track* track, ControllerEvent* evt);
        }
        
        /**
          * @brief Saves every event of one controller, so that they can all be put back on undo.
          */
        class ControlEventSnapshot
        {
            ptr_vector<ControllerEvent> m_events;
            int m_controller;
            
        public:
            
            ControlEventSnapshot() : m_controller(-1) {}
            
            void capture(const Track* track, const int controller);
            
            /** @brief Replace all current events of the captured controller by the saved ones */
            void restore(Track* track, Track::TrackVisitor* visitor);
        };
    }
}

#endif
