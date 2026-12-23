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


#ifndef __CLIPBOARD_H__
#define __CLIPBOARD_H__

namespace AriaMaestosa
{
    class Note;
    class ControllerEvent;
    
    namespace Clipboard
    {
        void  clear();
        void  add(Note* n);
        int   getSize();
        Note* getNote( int index );
        
        void  setBeatLength(const int beat_length_arg);
        int   getBeatLength();
        
        // ---- Control events. These are kept apart from notes, so that copying
        //      control events does not discard copied notes, and vice-versa.
        
        /** @brief Empty the control event clipboard and reset its metadata */
        void clearControlEvents();
        
        /**
          * @brief Add a control event to the clipboard, which takes ownership of it.
          * @note  The tick of the event must be relative to the start of the copied range.
          */
        void addControlEvent(ControllerEvent* evt);
        
        int              getControlEventAmount();
        ControllerEvent* getControlEvent(int index);
        
        /**
          * @brief Describe the range that was copied.
          * @param controller  ID of the controller the events were copied from
          * @param span        length in ticks of the copied range (events lie in [0, span])
          * @param beatLength  ticks per quarter note of the sequence the events come from
          */
        void setControlEventInfo(int controller, int span, int beatLength);
        
        /** @return the ID of the controller events were copied from, or -1 if none were ever copied */
        int  getControlEventController();
        int  getControlEventSpan();
        int  getControlEventBeatLength();
    }
    
}

#endif
