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

#include "Clipboard.h"
#include "ptr_vector.h"
#include "Midi/Note.h"
#include "Midi/ControllerEvent.h"

namespace AriaMaestosa
{

    /**
      * The clipboard will always delete notes you give it.
      * When you get notes from the Clipboard, or add notes to it,
      * always make a copy of the Note object using the copy constructor.
      */    
    namespace Clipboard
    {

        /** a vector to store copied notes */
        ptr_vector<Note> clipboard;
        
        /** store beat length of copied notes, in case you want to copy from a song to another with different beat lengths */
        int beat_length = 960;

        void clear()
        {
            clipboard.clearAndDeleteAll();
        }
        void setBeatLength(const int beat_length_arg)
        {
            beat_length = beat_length_arg;
        }
        int getBeatLength()
        {
            return beat_length;
        }

        void add(Note* n)
        {
            clipboard.push_back(n);
        }

        int getSize()
        {
            return clipboard.size();
        }

        Note* getNote( int index )
        {
            ASSERT_E(index, >=, 0);
            ASSERT_E(index, <, clipboard.size());

            return &clipboard[index];
        }


        // ------------------------------------------------------------------------------------------
        
        /** copied control events, with ticks relative to the start of the copied range */
        ptr_vector<ControllerEvent> control_clipboard;
        
        int control_controller  = -1;
        int control_span        = 0;
        int control_beat_length = 960;
        
        void clearControlEvents()
        {
            control_clipboard.clearAndDeleteAll();
            control_controller  = -1;
            control_span        = 0;
            control_beat_length = 960;
        }
        
        void addControlEvent(ControllerEvent* evt)
        {
            control_clipboard.push_back(evt);
        }
        
        int getControlEventAmount()
        {
            return control_clipboard.size();
        }
        
        ControllerEvent* getControlEvent(int index)
        {
            ASSERT_E(index, >=, 0);
            ASSERT_E(index, <, control_clipboard.size());
            
            return &control_clipboard[index];
        }
        
        void setControlEventInfo(int controller, int span, int beatLength)
        {
            control_controller  = controller;
            control_span        = span;
            control_beat_length = beatLength;
        }
        
        int getControlEventController()  { return control_controller;  }
        int getControlEventSpan()        { return control_span;        }
        int getControlEventBeatLength()  { return control_beat_length; }
    }

}
