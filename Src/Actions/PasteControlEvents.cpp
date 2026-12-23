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


#include "Actions/PasteControlEvents.h"
#include "Actions/EditAction.h"

#include "Clipboard.h"
#include "Midi/ControllerEvent.h"
#include "Midi/MeasureData.h"
#include "Midi/Sequence.h"
#include "Midi/Track.h"

#include "UnitTest.h"
#include "UnitTestUtils.h"

#include <cmath>
#include <wx/intl.h>

using namespace AriaMaestosa;
using namespace AriaMaestosa::Action;

// ----------------------------------------------------------------------------------------------------------

PasteControlEvents::PasteControlEvents(const int destTick, const int controller) :
    //I18N: (undoable) action name
    SingleTrackAction( _("paste control events") )
{
    m_dest_tick  = destTick;
    m_controller = controller;
}

// ----------------------------------------------------------------------------------------------------------

bool PasteControlEvents::canPasteInto(const int controller)
{
    return ControlEventUtils::canConvert(Clipboard::getControlEventController(), controller);
}

// ----------------------------------------------------------------------------------------------------------

/** @return the factor by which to scale copied ticks to paste them in a sequence with the given resolution */
static double getScale(const int ticksPerQuarterNote)
{
    const int copied_beat_length = Clipboard::getControlEventBeatLength();
    if (copied_beat_length <= 0) return 1.0;
    return (double)ticksPerQuarterNote / (double)copied_beat_length;
}

// ----------------------------------------------------------------------------------------------------------

int PasteControlEvents::getPastedSpan(const int ticksPerQuarterNote)
{
    return (int)round(Clipboard::getControlEventSpan() * getScale(ticksPerQuarterNote));
}

// ----------------------------------------------------------------------------------------------------------

void PasteControlEvents::perform()
{
    ASSERT(m_track != NULL);
    
    m_snapshot.capture(m_track, m_controller);
    
    if (not canPasteInto(m_controller) or m_dest_tick < 0) return;
    
    const int    beat_length = m_track->getSequence()->ticksPerQuarterNote();
    const double scale       = getScale(beat_length);
    const int    span        = getPastedSpan(beat_length);
    
    // the pasted range replaces whatever was there
    ControlEventUtils::removeInRange(m_track, m_visitor, m_controller, m_dest_tick, m_dest_tick + span);
    
    const int count = Clipboard::getControlEventAmount();
    for (int n=0; n<count; n++)
    {
        const ControllerEvent* source = Clipboard::getControlEvent(n);
        const int tick = m_dest_tick + (int)round(source->getTick() * scale);
        
        ControllerEvent* evt;
        if (source->getController() == m_controller)
        {
            evt = source->clone();
            evt->setTick(tick);
        }
        else
        {
            // converting between compatible controllers (see ControlEventUtils::canConvert)
            evt = new ControllerEvent(m_controller, tick, source->getValue());
        }
        
        ControlEventUtils::insert(m_track, evt);
    }
    
    MeasureData* md = m_track->getSequence()->getMeasureData();
    if (m_dest_tick + span > md->getTotalTickAmount()) md->extendToTick(m_dest_tick + span);
}

// ----------------------------------------------------------------------------------------------------------

void PasteControlEvents::undo()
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
namespace TestPasteControlEvents
{
    const int VOLUME = 7;
    const int PAN    = 10;
    
    struct Fixture
    {
        Sequence* m_seq;
        Track*    m_track;
        OwnerPtr<TestSequenceProvider> m_provider;
        
        Fixture()
        {
            Clipboard::clearControlEvents();
            
            m_seq      = new Sequence(NULL, NULL, NULL, NULL, false);
            m_provider = new TestSequenceProvider(m_seq);
            AriaMaestosa::setCurrentSequenceProvider(m_provider);
            
            m_track = new Track(m_seq);
            {
                OwnerPtr<Sequence::Import> import(m_seq->startImport());
                m_track->addControlEvent_import(0,    10, VOLUME);
                m_track->addControlEvent_import(960,  20, VOLUME);
                m_track->addControlEvent_import(1200, 25, PAN);
                m_track->addControlEvent_import(1440, 30, VOLUME);
                m_track->addControlEvent_import(1920, 40, VOLUME);
                m_track->addControlEvent_import(4000, 50, VOLUME);
                m_track->addControlEvent_import(4100, 60, VOLUME);
                m_track->addControlEvent_import(6000, 70, VOLUME);
            }
            m_seq->addTrack(m_track);
        }
        
        ~Fixture()
        {
            delete m_seq;
            Clipboard::clearControlEvents();
        }
        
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
    };
    
    UNIT_TEST( TestCopyFillsClipboard )
    {
        Fixture f;
        
        // copying control events must not discard notes in the note clipboard
        Clipboard::clear();
        Clipboard::add( new Note(f.m_track, 60, 0, 100, 80) );
        
        f.m_track->copyControlEvents(VOLUME, 960, 1920);
        
        require_e(Clipboard::getSize(), ==, 1, "note clipboard untouched");
        require_e(Clipboard::getControlEventController(), ==, VOLUME, "controller remembered");
        require_e(Clipboard::getControlEventSpan(), ==, 960, "span remembered");
        require_e(Clipboard::getControlEventAmount(), ==, 3, "events in range were copied, others not");
        require_e(Clipboard::getControlEvent(0)->getTick(), ==, 0,   "ticks are relative to range start");
        require_e(Clipboard::getControlEvent(1)->getTick(), ==, 480, "ticks are relative to range start");
        require_e(Clipboard::getControlEvent(2)->getTick(), ==, 960, "ticks are relative to range start");
        require_e(Clipboard::getControlEvent(2)->getValue(), ==, 40, "values copied");
        
        Clipboard::clear();
    }
    
    UNIT_TEST( TestPasteReplacesDestinationRange )
    {
        Fixture f;
        f.m_track->copyControlEvents(VOLUME, 960, 1920);
        
        require(PasteControlEvents::canPasteInto(VOLUME), "can paste to same controller");
        require_e(PasteControlEvents::getPastedSpan(960), ==, 960, "pasted span");
        
        f.m_track->action( new PasteControlEvents(3840, VOLUME) );
        
        // events at 4000 and 4100 were inside [3840, 4800] and get replaced; 6000 is outside
        require_e(f.dump(VOLUME), ==, std::string("0:10 960:20 1440:30 1920:40 3840:20 4320:30 4800:40 6000:70"),
                  "pasted events replace the destination range");
        require_e(f.dump(PAN), ==, std::string("1200:25"), "other controllers untouched");
        
        f.m_seq->undo();
        require_e(f.dump(VOLUME), ==, std::string("0:10 960:20 1440:30 1920:40 4000:50 4100:60 6000:70"),
                  "undo restores the original events");
    }
    
    UNIT_TEST( TestPasteIntoOtherController )
    {
        Fixture f;
        f.m_track->copyControlEvents(VOLUME, 960, 1440);
        
        require(PasteControlEvents::canPasteInto(PAN), "regular controllers are compatible");
        require(not PasteControlEvents::canPasteInto(PSEUDO_CONTROLLER_LYRICS), "can't paste values as lyrics");
        require(not PasteControlEvents::canPasteInto(PSEUDO_CONTROLLER_TEMPO), "can't paste volume as tempo");
        require(not PasteControlEvents::canPasteInto(PSEUDO_CONTROLLER_INSTRUMENT_CHANGE),
                "can't paste volume as instruments");
        
        f.m_track->action( new PasteControlEvents(960, PAN) );
        
        require_e(f.dump(PAN), ==, std::string("960:20 1440:30"), "volume curve pasted as pan");
        require_e(f.dump(VOLUME), ==, std::string("0:10 960:20 1440:30 1920:40 4000:50 4100:60 6000:70"),
                  "source untouched");
        
        f.m_seq->undo();
        require_e(f.dump(PAN), ==, std::string("1200:25"), "undo");
    }
    
    UNIT_TEST( TestPasteRefusesIncompatible )
    {
        Fixture f;
        
        require(not PasteControlEvents::canPasteInto(VOLUME), "nothing to paste in an empty clipboard");
        
        f.m_seq->addTextEvent( new TextEvent(PSEUDO_CONTROLLER_LYRICS, 0, wxT("hey")) );
        f.m_track->copyControlEvents(PSEUDO_CONTROLLER_LYRICS, 0, 960);
        require(not PasteControlEvents::canPasteInto(VOLUME), "can't paste lyrics as volume");
        
        f.m_track->action( new PasteControlEvents(0, VOLUME) );
        require_e(f.dump(VOLUME), ==, std::string("0:10 960:20 1440:30 1920:40 4000:50 4100:60 6000:70"),
                  "incompatible paste does nothing");
        f.m_seq->undo();
        require_e(f.dump(VOLUME), ==, std::string("0:10 960:20 1440:30 1920:40 4000:50 4100:60 6000:70"),
                  "undoing incompatible paste does nothing");
    }
    
    UNIT_TEST( TestCopyPasteLyrics )
    {
        Fixture f;
        f.m_seq->addTextEvent( new TextEvent(PSEUDO_CONTROLLER_LYRICS, 0,   wxT("one")) );
        f.m_seq->addTextEvent( new TextEvent(PSEUDO_CONTROLLER_LYRICS, 480, wxT("two")) );
        f.m_seq->addTextEvent( new TextEvent(PSEUDO_CONTROLLER_LYRICS, 3840, wxT("old")) );
        
        f.m_track->copyControlEvents(PSEUDO_CONTROLLER_LYRICS, 0, 960);
        f.m_track->action( new PasteControlEvents(3840, PSEUDO_CONTROLLER_LYRICS) );
        
        require_e(f.m_seq->getTextEventAmount(), ==, 4, "lyrics pasted, 'old' replaced");
        require_e(f.m_seq->getTextEvent(2)->getTick(), ==, 3840, "pasted lyric position");
        require(f.m_seq->getTextEvent(2)->getTextValue() == wxT("one"), "pasted lyric text");
        require_e(f.m_seq->getTextEvent(3)->getTick(), ==, 4320, "pasted lyric position");
        require(f.m_seq->getTextEvent(3)->getTextValue() == wxT("two"), "pasted lyric text");
        
        f.m_seq->undo();
        require_e(f.m_seq->getTextEventAmount(), ==, 3, "undo");
        require(f.m_seq->getTextEvent(2)->getTextValue() == wxT("old"), "undo restores replaced lyric");
    }
    
    UNIT_TEST( TestCopyPasteTempo )
    {
        Fixture f;
        f.m_track->addControlEvent( new ControllerEvent(PSEUDO_CONTROLLER_TEMPO, 0,   40) );
        f.m_track->addControlEvent( new ControllerEvent(PSEUDO_CONTROLLER_TEMPO, 960, 50) );
        
        f.m_track->copyControlEvents(PSEUDO_CONTROLLER_TEMPO, 0, 960);
        f.m_track->action( new PasteControlEvents(1920, PSEUDO_CONTROLLER_TEMPO) );
        
        require_e(f.dump(PSEUDO_CONTROLLER_TEMPO), ==, std::string("0:40 960:50 1920:40 2880:50"), "tempo pasted");
        
        f.m_seq->undo();
        require_e(f.dump(PSEUDO_CONTROLLER_TEMPO), ==, std::string("0:40 960:50"), "undo");
    }
    
    UNIT_TEST( TestPasteScalesToBeatLength )
    {
        Fixture f;
        
        // simulate events copied from a song with half this one's resolution
        const int beat = f.m_seq->ticksPerQuarterNote();
        Clipboard::clearControlEvents();
        Clipboard::setControlEventInfo(VOLUME, beat, beat / 2);
        Clipboard::addControlEvent( new ControllerEvent(VOLUME, 0,        90) );
        Clipboard::addControlEvent( new ControllerEvent(VOLUME, beat / 4, 100) );
        
        require_e(PasteControlEvents::getPastedSpan(beat), ==, beat * 2, "span is scaled");
        
        f.m_track->action( new PasteControlEvents(8 * beat, VOLUME) );
        
        ptr_vector<ControllerEvent> pasted;
        f.m_track->collectControlEvents(VOLUME, 8 * beat, 10 * beat, pasted);
        require_e(pasted.size(), ==, 2, "pasted events");
        require_e(pasted[0].getTick(), ==, 8 * beat,            "scaled tick");
        require_e(pasted[1].getTick(), ==, 8 * beat + beat / 2, "scaled tick");
    }
}
#endif
