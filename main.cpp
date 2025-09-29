#include <gtkmm/application.h>
#include <gtkmm/window.h>
#include <gtkmm/button.h>
#include <gtkmm/label.h>
#include <gtkmm/box.h>
#include <gtkmm/filechoosernative.h>
#include <gtk/gtk.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <filesystem>

class FileMergerWindow : public Gtk::Window {
public:
    FileMergerWindow();
    virtual ~FileMergerWindow() = default;

private:
    Gtk::Box m_main_box;
    Gtk::Box m_top_button_box;
    Gtk::Button m_select_files_button;
    Gtk::Button m_clear_files_button;
    Gtk::Button m_merge_button;
    Gtk::Label m_status_label;
    Gtk::Label m_selected_files_label;
    
    std::vector<std::string> m_selected_files;
    
    void on_select_files_clicked();
    void on_clear_files_clicked();
    void on_merge_clicked();
    void update_selected_files_display();
    bool merge_files(const std::string& output_filename);
    std::string get_display_name(const std::string& full_path);
};

FileMergerWindow::FileMergerWindow() 
    : m_main_box(Gtk::Orientation::VERTICAL, 10), // 10 px spacing
      m_top_button_box(Gtk::Orientation::HORIZONTAL, 5), // 5 px spacing
      m_select_files_button("Add More Files"),
      m_clear_files_button("Clear All"),
      m_merge_button("Merge Files"),
      m_status_label("Select files to merge"),
      m_selected_files_label("No files selected") {
    
    set_title("File Merger");
    set_default_size(400, 400);
    m_main_box.set_margin(10);
    
    // style clear button
    m_clear_files_button.set_margin_start(10);
    m_clear_files_button.set_css_classes({"destructive-action"}); // red
    
    // buttons for top horizontal box
    m_top_button_box.append(m_select_files_button);
    m_top_button_box.append(m_clear_files_button);
    
    // main vertical box
    m_main_box.append(m_top_button_box);
    m_main_box.append(m_selected_files_label);
    m_main_box.append(m_merge_button);
    m_main_box.append(m_status_label);
    
    // click events
    m_select_files_button.signal_clicked().connect(sigc::mem_fun(*this, &FileMergerWindow::on_select_files_clicked));
    m_clear_files_button.signal_clicked().connect(sigc::mem_fun(*this, &FileMergerWindow::on_clear_files_clicked));
    m_merge_button.signal_clicked().connect(sigc::mem_fun(*this, &FileMergerWindow::on_merge_clicked));
    
    set_child(m_main_box);
}

void FileMergerWindow::on_select_files_clicked() {
    GtkFileChooserNative* native;
    GtkWindow* parent = GTK_WINDOW(this->gobj());
    
    native = gtk_file_chooser_native_new("Add Files to Merge", parent, GTK_FILE_CHOOSER_ACTION_OPEN, "Add", "Cancel");
    
    gtk_file_chooser_set_select_multiple(GTK_FILE_CHOOSER(native), TRUE);
    
    // use explicit cast to GtkNativeDialog
    g_signal_connect(
        GTK_NATIVE_DIALOG(native), 
        "response", 
        G_CALLBACK(+[](GtkNativeDialog* native_dialog, gint response_id, gpointer user_data) 
    {
        FileMergerWindow* self = static_cast<FileMergerWindow*>(user_data);
        
        if (response_id == GTK_RESPONSE_ACCEPT) {            
            GtkFileChooser* chooser = GTK_FILE_CHOOSER(native_dialog);            
            GListModel* files = gtk_file_chooser_get_files(chooser);
            
            if (files) {
                guint n_files = g_list_model_get_n_items(files);
                for (guint i = 0; i < n_files; i++) {
                    GFile* file = static_cast<GFile*>(g_list_model_get_item(files, i));
                    if (file) {
                        gchar* path = g_file_get_path(file);
                        if (path) {
                            // check if file is already in the list - avoid duplicates
                            std::string new_file(path);
                            bool found = false;
                            for (const auto& existing_file : self->m_selected_files) {
                                if (existing_file == new_file) {
                                    found = true;
                                    break;
                                }
                            }
                            if (!found) {
                                self->m_selected_files.push_back(new_file);
                            }
                            g_free(path);
                        }
                        g_object_unref(file); // unref the file
                    }
                }
                g_object_unref(files); // unref the list model
            }
            
            self->update_selected_files_display();
            self->m_status_label.set_text("Files added. Ready to merge.");
        } else {
            self->m_status_label.set_text("File selection cancelled");
        }
        
        g_object_unref(native_dialog);
    }), this);
    
    gtk_native_dialog_show(GTK_NATIVE_DIALOG(native));
}

void FileMergerWindow::on_clear_files_clicked() {
    m_selected_files.clear();
    update_selected_files_display();
    m_status_label.set_text("All files cleared");
}

void FileMergerWindow::update_selected_files_display() {
    if (m_selected_files.empty()) {
        m_selected_files_label.set_text("No files selected");
        return;
    }
    
    std::string file_list = "Selected files (" + std::to_string(m_selected_files.size()) + "):\n";
    for (size_t i = 0; i < m_selected_files.size(); ++i) {
        file_list += std::to_string(i + 1) + ". " + get_display_name(m_selected_files[i]) + "\n";
    }
    m_selected_files_label.set_text(file_list);
}

void FileMergerWindow::on_merge_clicked() {
    if (m_selected_files.empty()) {
        m_status_label.set_text("No files selected to merge");
        return;
    }
    
    GtkFileChooserNative* native;
    GtkWindow* parent = GTK_WINDOW(this->gobj());
    
    native = gtk_file_chooser_native_new("Save Merged File As", parent, GTK_FILE_CHOOSER_ACTION_SAVE, "Save", "Cancel");
    
    gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(native), "merged_files.txt");
    
    // use explicit cast to GtkNativeDialog
    g_signal_connect(
        GTK_NATIVE_DIALOG(native), 
        "response", 
        G_CALLBACK(+[](GtkNativeDialog* native_dialog, gint response_id, gpointer user_data) 
    {
        FileMergerWindow* self = static_cast<FileMergerWindow*>(user_data);
        
        if (response_id == GTK_RESPONSE_ACCEPT) {
            GtkFileChooser* chooser = GTK_FILE_CHOOSER(native_dialog);
            GFile* file = gtk_file_chooser_get_file(chooser);
            
            if (file) {
                gchar* path = g_file_get_path(file);
                if (path) {
                    if (self->merge_files(path)) {
                        self->m_status_label.set_text("Files merged successfully!");
                    } else {
                        self->m_status_label.set_text("Error merging files");
                    }
                    g_free(path);
                }
                g_object_unref(file);
            }
        } else {
            self->m_status_label.set_text("Save cancelled");
        }
        
        g_object_unref(native_dialog);
    }), this);
    
    gtk_native_dialog_show(GTK_NATIVE_DIALOG(native));
}

std::string FileMergerWindow::get_display_name(const std::string& full_path) {
    try {
        // extract path components
        std::filesystem::path path(full_path);
        
        // last three path components
        auto it = path.end();
        std::vector<std::string> components;
        
        // up to 3 components (filename, parent, grandparent)
        for (int i = 0; i < 3 && it != path.begin(); i++) {
            --it;
            components.push_back(it->string());
        }
        
        // reverse order - grandparent/parent/filename
        std::reverse(components.begin(), components.end());
        
        // join with path separators
        std::string result;
        for (size_t i = 0; i < components.size(); i++) {
            if (i > 0) {
                result += "/";
            }
            result += components[i];
        }
        
        return result;
    } catch (const std::exception& e) {
        // if filesystem operations fail - return the original path 
        return full_path;
    }
}

bool FileMergerWindow::merge_files(const std::string& output_filename) {
    try {
        std::ofstream output_file(output_filename);
        if (!output_file.is_open()) {
            m_status_label.set_text("Error: Cannot create output file");
            return false;
        }
        
        for (const auto& filename : m_selected_files) {
            std::ifstream input_file(filename);            
            std::string display_name = get_display_name(filename);
            
            output_file << "// ===========================================\n";
            output_file << "// File: " << display_name << "\n";
            output_file << "// ===========================================\n\n";
            
            if (input_file.is_open()) {
                std::string line;
                while (std::getline(input_file, line)) {
                    output_file << line << "\n";
                }
                input_file.close();
            } else {
                output_file << "// ERROR: Could not read content of " << display_name << "\n";
            }
            
            output_file << "\n\n";
        }
        
        output_file.close();
        return true;
        
    } catch (const std::exception& e) {
        std::cout << "Error during merge: " << e.what() << std::endl;
        m_status_label.set_text("Error during file merge");
        return false;
    }
}

int main(int argc, char* argv[]) {
    auto app = Gtk::Application::create("com.example.filemerger");
    return app->make_window_and_run<FileMergerWindow>(argc, argv);
}