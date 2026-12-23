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


#include "Actions/MoveControlEvents.h"
#include "Actions/EditAction.h"

#include "Midi/ControllerEvent.h"
#include "Midi/MeasureData.h"
#include "Midi/Sequence.h"
#include "Midi/Track.h"

#include "UnitTest.h"
#include "UnitTestUtils.h"

#include <wx/intl.h>

using namespace AriaMaestosa;
using namespace AriaMaestosa::Action;

// ----------------------------------------------------------------------------------------------------------

MoveControlEvents::MoveControlEvents(const int controller, const int fromTick, const int toTick,
                                     const int tickDelta, const wxFloat64 valueDelta) :
    //I18N: (undoable) action name
    SingleTrackAction( _("move control events") )
{
    m_controller  = controller;
    m_from_tick   = std::min(fromTick, toTick);
    m_to_tick     = std::max(fromTick, toTick);
    m_tick_delta  = tickDelta;
    m_value_delta = (ControlEventUtils::hasAdjustableValue(controller) ? valueDelta : 0.0);
}

// ----------------------------------------------------------------------------------------------------------

void MoveControlEvents::perform()
{
    ASSERT(m_track != NULL);
    
    m_snapshot.capture(m_track, m_controller);
    
    if (not canMove(m_from_tick, m_tick_delta)) return; // can't move events before the song start
    
    ptr_vector<ControllerEvent> moved;
    m_track->collectControlEvents(m_controller, m_from_tick, m_to_tick, moved);
    
    // take the events away from where they were, and clear the place where they go
    ControlEventUtils::removeInRange(m_track, m_visitor, m_controller, m_from_tick, m_to_tick);
    ControlEventUtils::removeInRange(m_track, m_visitor, m_controller,
                                     m_from_tick + m_tick_delta, m_to_tick + m_tick_delta);
    
    int last_tick = -1;
    const int count = moved.size();
    for (int n=0; n<count; n++)
    {
        ControllerEvent* evt = moved.get(n);
        evt->setTick( evt->getTick() + m_tick_delta );
        
        if (m_value_delta != 0.0)
        {
            wxFloat64 value = evt->getValue() + m_value_delta;
            if      (value < 0.0)   value = 0.0;
            else if (value > 127.0) value = 127.0;
            evt->setValue(value);
        }
        
        if (evt->getTick() > last_tick) last_tick = evt->getTick();
        
        ControlEventUtils::insert(m_track, evt);
    }
    moved.clearWithoutDeleting(); // the track/sequence now owns them
    
    MeasureData* md = m_track->getSequence()->getMeasureData();
    if (last_tick > md->getTotalTickAmount()) md->extendToTick(last_tick);
}

// ----------------------------------------------------------------------------------------------------------

void MoveControlEvents::undo()
{
    m_snapshot.restore(m_track, m_visitor);
}

// ----------------------------------------------------------------------------------------------------------
// ----------------------------------------------------------------------------------------------------------

#if 0
#pragma mark -
#pragma mark Unit Tests
#endif

#if _MORE_DEBUG_CHECKS // keep test fixtures out of release builds
namespace TestMoveControlEvents
{
    const int VOLUME = 7;
    const int PAN    = 10;
    
    /** Builds a sequence with one track holding volume events at 0, 100, 200, 300, 400
      * and pan events at 100, 200 */
    struct Fixture
    {
        Sequence* m_seq;
        Track*    m_track;
        OwnerPtr<TestSequenceProvider> m_provider;
        
        Fixture()
        {
            m_seq      = new Sequence(NULL, NULL, NULL, NULL, false);
            m_provider = new TestSequenceProvider(m_seq);
            AriaMaestosa::setCurrentSequenceProvider(m_provider);
            
            m_track = new Track(m_seq);
            {
                OwnerPtr<Sequence::Import> import(m_seq->startImport());
                m_track->addControlEvent_import(0,   10, VOLUME);
                m_track->addControlEvent_import(100, 20, PAN);
                m_track->addControlEvent_import(100, 30, VOLUME);
                m_track->addControlEvent_import(200, 40, PAN);
                m_track->addControlEvent_import(200, 50, VOLUME);
                m_track->addControlEvent_import(300, 60, VOLUME);
                m_track->addControlEvent_import(400, 70, VOLUME);
            }
            m_seq->addTrack(m_track);
        }
        
        ~Fixture()
        {
            delete m_seq;
        }
        
        /** @return the events of 'controller' as "tick:value" pairs, e.g. "0:10 100:30" */
        std::string dump(const int controller)
        {
            ptr_vector<ControllerEvent> events;
            m_track->collectControlEvents(controller, 0, 1000000, events);
            std::string out;
            for (int n=0; n<events.size(); n++)
            {
                if (n > 0) out += " ";
                out += std::string(to_wxString(events[n].getTick()).mb_str()) + ":" +
                       std::string(to_wxString((int)events[n].getValue()).mb_str());
            }
            return out;
        }
        
        void requireOriginal()
        {
            require_e(dump(VOLUME), ==, std::string("0:10 100:30 200:50 300:60 400:70"), "volume restored");
            require_e(dump(PAN),    ==, std::string("100:20 200:40"),                    "pan untouched");
        }
    };
    
    UNIT_TEST( TestMoveRightOverwritesDestination )
    {
        Fixture f;
        
        f.m_track->action( new MoveControlEvents(VOLUME, 100, 200, 150, 0) );
        
        // 100 -> 250, 200 -> 350; the event at 300 was in the destination range and is overwritten
        require_e(f.dump(VOLUME), ==, std::string("0:10 250:30 350:50 400:70"), "volume events moved");
        require_e(f.dump(PAN),    ==, std::string("100:20 200:40"), "other controllers are not moved");
        
        f.m_seq->undo();
        f.requireOriginal();
    }
    
    UNIT_TEST( TestMoveLeft )
    {
        Fixture f;
        
        // reversed range bounds must work too
        f.m_track->action( new MoveControlEvents(VOLUME, 400, 300, -100, 0) );
        
        require_e(f.dump(VOLUME), ==, std::string("0:10 100:30 200:60 300:70"), "volume events moved left");
        
        f.m_seq->undo();
        f.requireOriginal();
    }
    
    UNIT_TEST( TestMoveBeforeStartIsRefused )
    {
        Fixture f;
        
        require(not MoveControlEvents::canMove(100, -101), "can't move before song start");
        require(MoveControlEvents::canMove(100, -100), "can move to song start");
        
        f.m_track->action( new MoveControlEvents(VOLUME, 100, 200, -150, 0) );
        f.requireOriginal();
        
        f.m_seq->undo();
        f.requireOriginal();
    }
    
    UNIT_TEST( TestChangeValueIsClamped )
    {
        Fixture f;
        
        f.m_track->action( new MoveControlEvents(VOLUME, 0, 200, 0, -25) );
        require_e(f.dump(VOLUME), ==, std::string("0:0 100:5 200:25 300:60 400:70"), "values lowered and clamped");
        
        f.m_track->action( new MoveControlEvents(VOLUME, 300, 400, 0, 60) );
        require_e(f.dump(VOLUME), ==, std::string("0:0 100:5 200:25 300:120 400:127"), "values raised and clamped");
        
        f.m_seq->undo();
        f.m_seq->undo();
        f.requireOriginal();
    }
    
    UNIT_TEST( TestMoveTempo )
    {
        Fixture f;
        f.m_track->addControlEvent( new ControllerEvent(PSEUDO_CONTROLLER_TEMPO, 0,   40) );
        f.m_track->addControlEvent( new ControllerEvent(PSEUDO_CONTROLLER_TEMPO, 960, 50) );
        f.m_track->addControlEvent( new ControllerEvent(PSEUDO_CONTROLLER_TEMPO, 1920, 60) );
        
        f.m_track->action( new MoveControlEvents(PSEUDO_CONTROLLER_TEMPO, 960, 1920, 960, 0) );
        
        require_e(f.m_seq->getTempoEventAmount(), ==, 3, "tempo event count");
        require_e(f.dump(PSEUDO_CONTROLLER_TEMPO), ==, std::string("0:40 1920:50 2880:60"), "tempo events moved");
        f.requireOriginal(); // other controllers untouched
        
        f.m_seq->undo();
        require_e(f.dump(PSEUDO_CONTROLLER_TEMPO), ==, std::string("0:40 960:50 1920:60"), "tempo undo");
    }
    
    UNIT_TEST( TestMoveLyricsKeepsText )
    {
        Fixture f;
        f.m_seq->addTextEvent( new TextEvent(PSEUDO_CONTROLLER_LYRICS, 0,   wxT("la")) );
        f.m_seq->addTextEvent( new TextEvent(PSEUDO_CONTROLLER_LYRICS, 480, wxT("di")) );
        f.m_seq->addTextEvent( new TextEvent(PSEUDO_CONTROLLER_LYRICS, 960, wxT("da")) );
        
        // the value change must be ignored for text events
        f.m_track->action( new MoveControlEvents(PSEUDO_CONTROLLER_LYRICS, 480, 960, 480, 10) );
        
        require_e(f.m_seq->getTextEventAmount(), ==, 3, "text event count");
        require_e(f.m_seq->getTextEvent(1)->getTick(), ==, 960,  "lyrics moved");
        require_e(f.m_seq->getTextEvent(2)->getTick(), ==, 1440, "lyrics moved");
        require(f.m_seq->getTextEvent(1)->getTextValue() == wxT("di"), "text kept");
        require(f.m_seq->getTextEvent(2)->getTextValue() == wxT("da"), "text kept");
        
        f.m_seq->undo();
        require_e(f.m_seq->getTextEventAmount(), ==, 3, "text event count after undo");
        require_e(f.m_seq->getTextEvent(1)->getTick(), ==, 480, "lyrics restored");
        require(f.m_seq->getTextEvent(1)->getTextValue() == wxT("di"), "text restored");
    }
}
#endif
