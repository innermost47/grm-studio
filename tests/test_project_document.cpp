// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The project the studio holds (app/project/project_document.hpp; Anthony, 16/12/2026), on the first session opened
// without a sound card: untitled and unchanged at first; changed once an instrument moves; saved (Save As when
// untitled, the extension added), then saved again where it was without asking; a new project asks first what to do
// with the changes (cancel: nothing; don't save: the first project, untitled), the file opened again as it was saved,
// the changes saved before going on, a file broken or gone refused (the project playing kept, a file gone forgotten),
// the projects opened last remembered across launches, the last first. A question asked in the view (a modal): its
// answers as buttons, a new question closing the last unanswered.
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/preferences/studio_preferences.hpp"
#include "app/project/project_document.hpp"
#include "app/studio_application.hpp"
#include "app/studio_view.hpp"
#include "app/style/studio_look_and_feel.hpp"
#include "app/widgets/choice_dialog.hpp"
#include "constants/ui/studio_layout.hpp"
#include "models/studio_project.hpp"
#include "session/project/project_file.hpp"
#include "support/simulated_studio.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
constexpr double RATE = 48000.0;
constexpr int BLOCK = 128;

struct Asked
{
    juce::String title;
    int answers = 0;
};
} // namespace

int main()
{
    test::TestReport report("project_document");
    const juce::ScopedJuceInitialiser_GUI juce;
    ui::StudioLookAndFeel look;
    juce::LookAndFeel::setDefaultLookAndFeel(&look);
    const juce::File folder = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("grms_project_document");
    folder.deleteRecursively();
    folder.createDirectory();
    {
        const StudioProject first = ui::StudioApplication::first_setup().project;
        ui::StudioAudio audio(test::simulated_studio(RATE, BLOCK), false);
        audio.open_now(RATE, BLOCK);
        ui::StudioView view(audio);
        view.setSize(ui::layout::WINDOW_WIDTH, ui::layout::WINDOW_HEIGHT);
        ui::StudioPreferences preferences(folder.getChildFile("studio.settings"));

        std::vector<Asked> asked;
        int answer = -1;     // what the next question is answered
        int chooser = 0;     // times a file was chosen
        juce::File choice;   // the file chosen next
        ui::ProjectDocument document(
            audio, preferences, first,
            [&](const juce::String& title, const juce::String&, const juce::StringArray& answers,
                std::function<void(int)> answered) {
                asked.push_back({title, answers.size()});
                answered(answer);
            },
            [&](bool, const juce::File&, std::function<void(const juce::File&)> chosen) {
                ++chooser;
                chosen(choice);
            });
        audio.on_session = [&] {
            document.session_opened();
            view.refresh();
        };
        const auto project = [&] { return audio.session()->setup().project; };

        report.expect(document.name() == "Untitled" && !document.modified() && document.file() == juce::File(),
                      "at first: untitled, unchanged");
        Pose moved = audio.session()->setup().project.players[0].place;
        moved.position.y += 0.5;
        audio.session()->move_player(0, moved);
        report.expect(document.modified(), "a player moved with their stand: changed");

        choice = folder.getChildFile("Song");
        bool saved = false;
        document.save([&](bool done) { saved = done; });
        const juce::File song = folder.getChildFile("Song.grms");
        report.expect(saved && chooser == 1 && document.file() == song && song.existsAsFile() &&
                          !document.modified() && document.name() == "Song" &&
                          ProjectFile::load(ui::ProjectDocument::path_of(song)) == project(),
                      "untitled saved: where it is chosen, the extension added, unchanged since");

        audio.session()->set_tempo(120.0);
        report.expect(document.modified(), "the tempo changed: changed");
        document.save();
        report.expect(chooser == 1 && !document.modified() &&
                          ProjectFile::load(ui::ProjectDocument::path_of(song)).tempo == 120.0,
                      "saved again where it was, without asking where");

        audio.session()->set_tempo(70.0);
        answer = 2; // cancel
        document.create();
        report.expect(asked.size() == 1 && asked[0].answers == 3 && document.modified() && document.file() == song &&
                          project().tempo == 70.0,
                      "a new project asks first what to do with the changes; cancelled: nothing changes");
        answer = 1; // don't save
        document.create();
        report.expect(asked.size() == 2 && project() == first && document.file() == juce::File() &&
                          !document.modified() && ProjectFile::load(ui::ProjectDocument::path_of(song)).tempo == 120.0,
                      "the changes let go: the first project, untitled; the file as it was saved");

        document.open(song); // nothing to lose: no question
        report.expect(asked.size() == 2 && document.file() == song && !document.modified() &&
                          project().tempo == 120.0 && project().players[0].place == moved,
                      "the file opened again as it was saved (the tempo, the player where they were moved)");

        audio.session()->set_tempo(100.0);
        answer = 0; // save
        bool went_on = false;
        document.close_then([&] { went_on = true; });
        report.expect(went_on && !document.modified() &&
                          ProjectFile::load(ui::ProjectDocument::path_of(song)).tempo == 100.0,
                      "the changes saved before going on (quit)");

        const juce::File other = folder.getChildFile("Other.grms");
        choice = other;
        document.save_as();
        report.expect(document.file() == other && document.recent().getNumFiles() == 2 &&
                          document.recent().getFile(0) == other && document.recent().getFile(1) == song,
                      "saved as another file: the projects opened last, the last first");

        const juce::File broken = folder.getChildFile("Broken.grms");
        broken.replaceWithText("{\"format\": \"GRM Studio project\", \"version\": 1, \"project\": {\"tempo\": 9999}}");
        const std::size_t before = asked.size();
        document.open(broken);
        report.expect(asked.size() == before + 1 && asked.back().title == "The project could not open" &&
                          asked.back().answers == 1 && document.file() == other && project().tempo == 100.0,
                      "a broken file refused, saying so; the project playing kept");
        other.deleteFile();
        document.open(other);
        report.expect(asked.size() == before + 2 && document.recent().getNumFiles() == 1 &&
                          document.recent().getFile(0) == song,
                      "a file gone refused, and forgotten");

        ui::StudioPreferences again(folder.getChildFile("studio.settings"));
        juce::RecentlyOpenedFilesList remembered;
        remembered.restoreFromString(again.recent_projects());
        report.expect(remembered.getNumFiles() == 1 && remembered.getFile(0) == song,
                      "the projects opened last remembered across launches");

        int first_answer = -2;
        view.ask("First", "A question.", {"Yes", "No"}, [&](int a) { first_answer = a; });
        ui::ChoiceDialog* question = view.question();
        int clicked = -1;
        question->on_answer = [&](int a) { clicked = a; };
        question->answer(1).onClick();
        const bool buttons = clicked == 1 && question->preferred_height(400) > 0 && question->answer(0).getToggleState();
        view.ask("Second", "Another.", {"OK"}, [](int) {});
        report.expect(buttons && first_answer == -1 && view.question() != nullptr,
                      "a question in the view: its answers as buttons (the first in the accent); a new one closes "
                      "the last, unanswered");
    }
    folder.deleteRecursively();
    juce::LookAndFeel::setDefaultLookAndFeel(nullptr);
    return report.finish();
}
