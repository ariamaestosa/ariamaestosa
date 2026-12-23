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


#include "Actions/ControlEventUtils.h"

#include "Midi/ControllerEvent.h"
#include "Midi/Sequence.h"
#include "Midi/Track.h"

#include <climits>

using namespace AriaMaestosa;
using namespace AriaMaestosa::Action;

// ----------------------------------------------------------------------------------------------------------

ControlEventUtils::ControllerKind ControlEventUtils::getKind(const int controller)
{
    switch (controller)
    {
        case PSEUDO_CONTROLLER_TEMPO:             return KIND_TEMPO;
        case PSEUDO_CONTROLLER_LYRICS:            return KIND_TEXT;
        case PSEUDO_CONTROLLER_INSTRUMENT_CHANGE: return KIND_INSTRUMENT;
        default:                                  return KIND_CONTINUOUS;
    }
}

// ----------------------------------------------------------------------------------------------------------

bool ControlEventUtils::canConvert(const int from, const int to)
{
    if (from < 0 or to < 0) return false;
    if (from == to) return true;
    
    // values of regular controllers all lie in [0, 127] with the same orientation, so they can be
    // pasted into one another (e.g. copy a volume curve to the expression controller)
    return getKind(from) == KIND_CONTINUOUS and getKind(to) == KIND_CONTINUOUS;
}

// ----------------------------------------------------------------------------------------------------------

bool ControlEventUtils::hasAdjustableValue(const int controller)
{
    const ControllerKind kind = getKind(controller);
    return kind == KIND_CONTINUOUS or kind == KIND_TEMPO;
}

// ----------------------------------------------------------------------------------------------------------

void ControlEventUtils::removeInRange(Track* track, Track::TrackVisitor* visitor, const int controller,
                                      const int fromTick, const int toTick)
{
    Sequence* sequence = track->getSequence();
    
    if (controller == PSEUDO_CONTROLLER_TEMPO)
    {
        for (int n = sequence->getTempoEventAmount() - 1; n >= 0; n--)
        {
            const int tick = sequence->getTempoEvent(n)->getTick();
            if (tick >= fromTick and tick <= toTick) sequence->eraseTempoEvent(n);
        }
    }
    else if (controller == PSEUDO_CONTROLLER_LYRICS)
    {
        for (int n = sequence->getTextEventAmount() - 1; n >= 0; n--)
        {
            const TextEvent* evt = sequence->getTextEvent(n);
            if (evt->getController() != controller) continue;
            if (evt->getTick() >= fromTick and evt->getTick() <= toTick) sequence->eraseTextEvent(n);
        }
    }
    else
    {
        ptr_vector<ControllerEvent>& events = visitor->getControlEventVector();
        for (int n = events.size() - 1; n >= 0; n--)
        {
            if (events[n].getController() != controller) continue;
            if (events[n].getTick() >= fromTick and events[n].getTick() <= toTick) events.erase(n);
        }
    }
}

// ----------------------------------------------------------------------------------------------------------

void ControlEventUtils::insert(Track* track, ControllerEvent* evt)
{
    if (evt->getController() == PSEUDO_CONTROLLER_LYRICS)
    {
        TextEvent* text = dynamic_cast<TextEvent*>(evt);
        ASSERT(text != NULL);
        track->getSequence()->addTextEvent(text);
    }
    else
    {
        // also redirects tempo events to the sequence
        track->addControlEvent(evt);
    }
}

// ----------------------------------------------------------------------------------------------------------
// ----------------------------------------------------------------------------------------------------------

void ControlEventSnapshot::capture(const Track* track, const int controller)
{
    m_events.clearAndDeleteAll();
    m_controller = controller;
    track->collectControlEvents(controller, INT_MIN, INT_MAX, m_events);
}

// ----------------------------------------------------------------------------------------------------------

void ControlEventSnapshot::restore(Track* track, Track::TrackVisitor* visitor)
{
    if (m_controller == -1) return; // nothing was captured
    
    ControlEventUtils::removeInRange(track, visitor, m_controller, INT_MIN, INT_MAX);
    
    // re-insert copies, so that the snapshot can be restored again if needed
    const int count = m_events.size();
    for (int n=0; n<count; n++)
    {
        ControlEventUtils::insert(track, m_events[n].clone());
    }
}
