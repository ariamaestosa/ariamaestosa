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

#include <wx/intl.h>

#include "AriaCore.h"
#include "Actions/EditAction.h"
#include "Actions/InsertEmptyMeasures.h"
#include "Actions/RemoveMeasures.h"
#include "Midi/MeasureData.h"
#include "Midi/Sequence.h"
#include "Midi/Track.h"
#include "UnitTest.h"

using namespace AriaMaestosa;
using namespace AriaMaestosa::Action;

// --------------------------------------------------------------------------------------------------------

InsertEmptyMeasures::InsertEmptyMeasures(int measureID, int amount) :
    //I18N: (undoable) action name
    MultiTrackAction( _("insert measures") )
{
    m_measure_ID = measureID;
    m_amount = amount;
}

// --------------------------------------------------------------------------------------------------------

InsertEmptyMeasures::~InsertEmptyMeasures()
{
}

// --------------------------------------------------------------------------------------------------------

void InsertEmptyMeasures::undo()
{
    Action::RemoveMeasures opposite_action( m_measure_ID, m_measure_ID + m_amount );
    opposite_action.setParentSequence( m_sequence, m_visitor->clone() );
    opposite_action.perform();
    //undo_obj.restoreState(track);
}

// --------------------------------------------------------------------------------------------------------

void InsertEmptyMeasures::perform()
{
    ASSERT(m_sequence != NULL);
    
    MeasureData* md = m_sequence->getMeasureData();

    // convert measures into midi ticks
    const int amountInTicks = m_amount * md->measureLengthInTicks(m_measure_ID);
    const int afterTick = md->firstTickInMeasure(m_measure_ID) - 1;
    
    {
        ScopedMeasureTransaction tr(md->startTransaction());
        
        tr->setMeasureAmount( md->getMeasureAmount() + m_amount );
    
        // move all notes that are after given start tick by the necessary amount
        const int trackAmount = m_sequence->getTrackAmount();
        for (int t=0; t<trackAmount; t++)
        {
            Track* track = m_sequence->getTrack(t);
            
            // ----------------- move note events -----------------
            const int noteAmount = track->getNoteAmount();
            for (int n=0; n<noteAmount; n++)
            {
                Note* note = track->getNote(n);
                if (note->getTick() > afterTick)
                {
                    note->setTick(note->getTick() + amountInTicks);
                    note->setEndTick(note->getEndTick() + amountInTicks);
                }
            }
            // ----------------- move control events -----------------
            
            OwnerPtr<Track::TrackVisitor> tvisitor(m_visitor->getNewTrackVisitor(t));
            ptr_vector<ControllerEvent>& ctrl = tvisitor->getControlEventVector();
            
            const int controlAmount = ctrl.size();
            for (int n=0; n<controlAmount; n++)
            {
                if (ctrl[n].getTick() > afterTick)
                {
                    ctrl[n].setTick( ctrl[n].getTick() + amountInTicks );
                }
            }
            
            track->reorderNoteVector();
            track->reorderNoteOffVector();
        }
        
        // ----------------- move tempo events -----------------
        const int tempo_event_amount = m_sequence->getTempoEventAmount();
        if (tempo_event_amount>0)
        {
            //const int first_tick = getMeasureData()->firstTickInMeasure(measureID+1) - 1;
            //const int amountInTicks = amount * getMeasureData()->measureLengthInTicks(measureID+1);
            for (int n=0; n<tempo_event_amount; n++)
            {
                const int tick = m_sequence->getTempoEvent(n)->getTick();
                if (tick > afterTick)
                {
                    //std::cout << "starting at " << seq->tempoEvents[n].getTick() << std::endl;
                    m_sequence->setTempoEventTick(n, tick + amountInTicks);
                }
            }
        }
        
        // ----------------- move text events -----------------
        const int text_event_amount = m_sequence->getTextEventAmount();
        if (text_event_amount>0)
        {
            //const int first_tick = getMeasureData()->firstTickInMeasure(measureID+1) - 1;
            //const int amountInTicks = amount * getMeasureData()->measureLengthInTicks(measureID+1);
            for (int n=0; n<text_event_amount; n++)
            {
                const int tick = m_sequence->getTextEvent(n)->getTick();
                if (tick > afterTick)
                {
                    //std::cout << "starting at " << seq->tempoEvents[n].getTick() << std::endl;
                    m_sequence->setTextEventTick(n, tick + amountInTicks);
                }
            }
        }
        
        // ----------------- move time sig changes -----------------
        if (not md->isMeasureLengthConstant())
        {
            const int timeSigAmount = md->getTimeSigAmount();
            for (int n=0; n<timeSigAmount; n++)
            {
                if (md->getTimeSig(n).getMeasure() >= m_measure_ID + 1 and
                    n != 0 /* dont move first time sig event*/ )
                {
                    tr->setTimesigMeasure(n, md->getTimeSig(n).getMeasure() + m_amount);
                }
            }//next
        }//endif
        
    } // end transaction
    
}

// ----------------------------------------------------------------------------------------------------------
// ----------------------------------------------------------------------------------------------------------

#if 0
#pragma mark -
#pragma mark Unit Tests
#endif

#if _MORE_DEBUG_CHECKS // so that utility classes are not compiled in when unit tests are disabled
namespace InsertMeasuresTest
{
    /**
      * @return the n-th control event of the given controller in the track.
      * (Track::getControllerEvent ignores its controller argument and indexes all control events.)
      */
    ControllerEvent* nthControlEvent(Track* t, const int n, const int controller)
    {
        int found = 0;
        const int count = t->getControllerEventAmount(false, false);
        for (int i=0; i<count; i++)
        {
            ControllerEvent* evt = t->getControllerEvent(i, controller);
            if (evt->getController() != controller) continue;
            if (found == n) return evt;
            found++;
        }
        require(false, "requested control event exists");
        return NULL;
    }
    
    
    class TestSeqProvider : public ICurrentSequenceProvider
    {
    public:
        Sequence* m_seq;
        
        TestSeqProvider()
        {
            m_seq = new Sequence(NULL, NULL, NULL, NULL, false);
            AriaMaestosa::setCurrentSequenceProvider(this);
            
            Track* t = new Track(m_seq);
            
            const int beatLen = m_seq->ticksPerQuarterNote();
            
            // make a factory sequence to work from
            {
                OwnerPtr<Sequence::Import> import(m_seq->startImport());
                for (int n=0; n<16; n++)
                {
                    t->addNote_import(100 + n           /* pitch  */,
                                      n*beatLen         /* start  */,
                                      (n+1)*beatLen - 1 /* end    */,
                                      127               /* volume */, -1);
                }
                // addControlEvent_import expects events in tick order, so interleave both controllers
                for (int n=0; n<32; n++)
                {
                    t->addControlEvent_import((n*beatLen)/2 /* tick */, 64+n*2 /* value */,  0 /* controller */);
                    t->addControlEvent_import((n*beatLen)/2 /* tick */, 64-n*2 /* value */,  1 /* controller */);
                }
            }
            
            require_e(t->getNoteAmount(), ==, 16, "sanity check"); // sanity check on the way...
            require_e(t->getControllerEventAmount(0), ==, 32, "Controller events OK");
            require_e(t->getControllerEventAmount(1), ==, 32, "Controller events OK");

            m_seq->addTrack(t);            
        }
        
        ~TestSeqProvider()
        {
            delete m_seq;
        }
        
        virtual Sequence* getCurrentSequence()
        {
            return m_seq;
        }
        
        virtual GraphicalSequence* getCurrentGraphicalSequence()
        {
            return NULL;
        }
        
        void verifyUndo()
        {
            Track* t = m_seq->getTrack(0);
            
            const int beatLen = m_seq->ticksPerQuarterNote();
            
            require(t->getNoteAmount() == 16, "the number of events is fine on undo");
            require(t->getNoteOffVector().size() == 16, "Note off vector is fine on undo");

            for (int n=0; n<16; n++)
            {
                require(t->getNote(n)->getTick()    == n*beatLen, "events were properly restored");
                require(t->getNote(n)->getPitchID() == 100 + n,   "events were properly restored");
                require(t->getNoteOffVector()[n].getEndTick() == (n + 1)*beatLen - 1,
                        "Note off vector was properly restored");
            }
            
            for (int n=0; n<32; n++)
            {
                require(nthControlEvent(t, n, 0 /* controller */)->getTick() == (n*beatLen)/2,
                        "control events were properly restored");
                require(nthControlEvent(t, n, 0 /* controller */)->getValue() == 64+n*2,
                        "control events were properly restored");
            }
            for (int n=0; n<32; n++)
            {
                require(nthControlEvent(t, n, 1 /* controller */)->getTick() == (n*beatLen)/2,
                        "control events were properly restored");
                require(nthControlEvent(t, n, 1 /* controller */)->getValue() == 64-n*2,
                        "control events were properly restored");
            }
        }
    };
    
    // ----------------------------------------------------------------------------------------------------------
    
    UNIT_TEST(TestInsert)
    {
        TestSeqProvider provider;
        Track* t = provider.m_seq->getTrack(0);
        
        // test the action
        provider.m_seq->action(new InsertEmptyMeasures(2 /* insert at */, 2 /* amount of measures to insert */));
        
        // TODO: test this action on multiple tracks, not only one
        // TODO: test this action on tempo events too
        
        // verify the data is OK        
        const int beatLen = provider.m_seq->ticksPerQuarterNote();
        
        require(t->getNoteAmount() == 16, "the number of events is fine");
        require(t->getNoteOffVector().size() == 16, "Note off vector is fine");
        require(t->getControllerEventAmount(0) == 32, "Controller 0 events OK");
        require(t->getControllerEventAmount(1) == 32, "Controller 1 events OK");

        const int insertedShift = 2*(beatLen*4); // two measures of 4 beats were inserted

        // verify notes
        for (int n=0; n<8; n++)
        {
            require(t->getNote(n)->getTick()    == n*beatLen, "events were properly modified by action");
            require(t->getNote(n)->getPitchID() == 100 + n,   "events were properly modified by action");
            require(t->getNoteOffVector()[n].getEndTick() == (n + 1)*beatLen - 1,
                    "Note off vector was properly modified by action");
        }
        for (int n=8; n<16; n++)
        {
            require(t->getNote(n)->getTick() == insertedShift + n*beatLen, "events were properly modified by action");
            require(t->getNote(n)->getPitchID() == 100 + n,   "events were properly modified by action");
            require(t->getNoteOffVector()[n].getEndTick() == insertedShift + (n + 1)*beatLen - 1,
                    "Note off vector was properly modified by action");
        }
        
        // verify control events
        for (int n=0; n<16; n++)
        {
            require_e(nthControlEvent(t, n, 0 /* controller */)->getTick(), ==, (n*beatLen)/2,
                      "control events were properly modified");
            require_e((int)(nthControlEvent(t, n, 0 /* controller */)->getValue()), ==, 64+n*2,
                      "control events were properly modified");
        }
        for (int n=0; n<16; n++)
        {
            require_e(nthControlEvent(t, n, 1 /* controller */)->getTick(), ==, (n*beatLen)/2,
                    "control events were properly modified");
            require_e((int)(nthControlEvent(t, n, 1 /* controller */)->getValue()), ==, 64-n*2,
                    "control events were properly modified");
        }
        for (int n=16; n<32; n++)
        {
            require_e(nthControlEvent(t, n, 0 /* controller */)->getTick(), ==, insertedShift + (n*beatLen)/2,
                      "control events were properly modified");
            require_e((int)(nthControlEvent(t, n, 0 /* controller */)->getValue()), ==, 64+n*2,
                      "control events were properly modified");
        }
        for (int n=16; n<32; n++)
        {
            require_e(nthControlEvent(t, n, 1 /* controller */)->getTick(), ==, insertedShift + (n*beatLen)/2,
                      "control events were properly modified");
            require_e((int)(nthControlEvent(t, n, 1 /* controller */)->getValue()), ==, 64-n*2,
                      "control events were properly modified");
        }
        
        // verify undo
        provider.m_seq->undo();
        provider.verifyUndo();
    }
}
#endif
