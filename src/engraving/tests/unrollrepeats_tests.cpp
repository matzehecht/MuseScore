/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore Limited and others
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include <gtest/gtest.h>

#include "engraving/dom/chord.h"
#include "engraving/dom/masterscore.h"
#include "engraving/dom/measure.h"
#include "engraving/dom/note.h"
#include "engraving/dom/segment.h"

#include "utils/scorerw.h"
#include "utils/scorecomp.h"

using namespace mu::engraving;

static const muse::io::path_t UNROLLREPEATS_DATA_DIR("unrollrepeats_data/");

class Engraving_UnrollRepeatsTests : public ::testing::Test
{
};

//---------------------------------------------------------
///   clefKeyTs
///   unroll a score with a complex system of
///   clef, key, time signature changes.
//---------------------------------------------------------

TEST_F(Engraving_UnrollRepeatsTests, DISABLED_clefKeyTs)
{
    MasterScore* score = ScoreRW::readScore(UNROLLREPEATS_DATA_DIR + "clef-key-ts-test.mscx");

    MasterScore* unrolled = score->unrollRepeats();

    EXPECT_TRUE(ScoreComp::saveCompareScore(unrolled, "clef-key-ts-test.mscx", UNROLLREPEATS_DATA_DIR + "clef-key-ts-ref.mscx"));
}

//---------------------------------------------------------
///   pickupMeasure
///   unroll a score with a pickup measure.
///   pickup measure should get merged to a full bar on repeat
//---------------------------------------------------------

TEST_F(Engraving_UnrollRepeatsTests, DISABLED_pickupMeasure)
{
    MasterScore* score = ScoreRW::readScore(UNROLLREPEATS_DATA_DIR + "pickup-measure-test.mscx");

    MasterScore* unrolled = score->unrollRepeats();

    EXPECT_TRUE(ScoreComp::saveCompareScore(unrolled, "pickup-measure-test.mscx", UNROLLREPEATS_DATA_DIR + "pickup-measure-ref.mscx"));
}

//---------------------------------------------------------
///   playOnPasses
///   notes restricted to repeat passes must be resolved when unrolling:
///   the unrolled score has no repeats, so a note that isn't played
///   on a pass becomes a not played note in the corresponding copy
//---------------------------------------------------------

static std::vector<Note*> notesOfMeasure(const Measure* measure)
{
    std::vector<Note*> notes;

    for (const Segment* seg = measure->first(SegmentType::ChordRest); seg; seg = seg->next(SegmentType::ChordRest)) {
        for (const EngravingItem* item : seg->elist()) {
            if (item && item->isChord()) {
                for (Note* note : toChord(item)->notes()) {
                    notes.push_back(note);
                }
            }
        }
    }

    return notes;
}

TEST_F(Engraving_UnrollRepeatsTests, playOnPasses)
{
    // [GIVEN] D.C. al Fine with the Fine in measure 3: measures 1-3 are played twice, 1-6 then 1-3
    MasterScore* score = ScoreRW::readScore(muse::io::path_t("repeat_data/repeat07.mscx"));
    ASSERT_TRUE(score);

    // [GIVEN] Measure 1 is played on the second pass only, measure 2 on the first pass only
    for (Note* note : notesOfMeasure(score->firstMeasure())) {
        note->setPlayOnPasses({ 2 });
    }
    for (Note* note : notesOfMeasure(score->firstMeasure()->nextMeasure())) {
        note->setPlayOnPasses({ 1 });
    }

    // [WHEN] The repeats are unrolled
    MasterScore* unrolled = score->unrollRepeats();
    ASSERT_TRUE(unrolled);

    std::vector<const Measure*> measures;
    for (const Measure* m = unrolled->firstMeasure(); m; m = m->nextMeasure()) {
        measures.push_back(m);
    }

    ASSERT_EQ(measures.size(), 9);

    // [THEN] The notes that were skipped on their pass are not played, and no restriction is left
    const std::vector<bool> expectedPlayed = { false, true, true, true, true, true, true, false, true };

    for (size_t i = 0; i < measures.size(); ++i) {
        const std::vector<Note*> notes = notesOfMeasure(measures[i]);
        ASSERT_FALSE(notes.empty()) << "measure " << i + 1;

        for (const Note* note : notes) {
            EXPECT_EQ(note->play(), expectedPlayed[i]) << "measure " << i + 1;
            EXPECT_TRUE(note->playOnPasses().empty()) << "measure " << i + 1;
        }
    }

    // [THEN] The original score is not modified
    for (const Note* note : notesOfMeasure(score->firstMeasure())) {
        EXPECT_TRUE(note->play());
        EXPECT_EQ(note->playOnPasses(), std::vector<int>({ 2 }));
    }

    delete unrolled;
    delete score;
}
