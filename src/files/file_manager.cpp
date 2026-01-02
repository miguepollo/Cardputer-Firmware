/*
 * Cardputer ADV - File Manager Implementation
 */

#include "files/file_manager.hpp"
#include "esp_log.h"
#include "esp_spiffs.h"
#include "esp_vfs_fat.h"
#include "driver/sdspi_host.h"
#include "driver/spi_master.h"
#include "sdmmc_cmd.h"
#include <cstring>
#include <cstdio>
#include <sys/stat.h>

static const char* TAG = "FileManager";

namespace files {

bool FileManager::init() {
    if (initialized_) {
        ESP_LOGW(TAG, "File Manager ya inicializado");
        return true;
    }

    ESP_LOGI(TAG, "Iniciando File Manager...");

    // Configurar SPI para SD card
    esp_err_t ret;

    // Montar filesystem
    esp_vfs_fat_sdmmc_mount_config_t mount_config = {
        .format_if_mount_failed = false,
        .max_files = 5,
        .allocation_unit_size = 16 * 1024
    };

    sdmmc_card_t* card;
    sdmmc_host_t host = SDMMC_HOST_DEFAULT();

    // Configurar para SPI mode
    host.flags = SDMMC_HOST_FLAG_SPI;
    host.max_freq_khz = SDMMC_FREQ_PROBING;

    sdmmc_slot_config_t slot_config = SDMMC_SLOT_CONFIG_DEFAULT();

    // Configurar pines SPI
    slot_config.gpio_miso = cardputer::pins::SD_MISO;
    slot_config.gpio_mosi = cardputer::pins::SD_MOSI;
    slot_config.gpio_sck = cardputer::pins::SD_CLK;
    slot_config.gpio_cd = SDMMC_SLOT_NO_CD;
    slot_config.gpio_wp = SDMMC_SLOT_NO_WP;

    // Montar
    ret = esp_vfs_fat_sdmmc_mount(
        mount_point_,
        &host,
        &slot_config,
        &mount_config,
        &card
    );

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Error montando SD card: %s", esp_err_to_name(ret));
        state_ = FileManagerState::ERROR;
        return false;
    }

    // Obtener info de la tarjeta
    sdmmc_card_print_info(stdout, card);

    total_space_ = (uint64_t)card->cs_capacity * 512;
    updateSpaceInfo();

    // Crear estructura de directorios
    createDirectoryStructure();

    state_ = FileManagerState::MOUNTED;
    initialized_ = true;

    ESP_LOGI(TAG, "File Manager iniciado - Mount: %s", mount_point_);
    ESP_LOGI(TAG, "Espacio: %llu / %llu bytes libres", getFreeSpace(), total_space_);

    return true;
}

void FileManager::deinit() {
    if (state_ == FileManagerState::MOUNTED) {
        esp_vfs_fat_sdmmc_unmount();
        state_ = FileManagerState::NOT_MOUNTED;
    }
    initialized_ = false;
}

bool FileManager::setCurrentPath(const std::string& path) {
    if (!isMounted()) return false;

    // Verificar que el path existe y es directorio
    struct stat st;
    if (stat(path.c_str(), &st) != 0 || !S_ISDIR(st.st_mode)) {
        ESP_LOGE(TAG, "Path inválido o no es directorio: %s", path.c_str());
        return false;
    }

    current_path_ = path;
    return true;
}

std::string FileManager::getParentPath() const {
    if (current_path_ == mount_point_ || current_path_ == "/") {
        return current_path_;
    }

    size_t pos = current_path_.find_last_of('/');
    if (pos == 0) return "/";

    return current_path_.substr(0, pos);
}

std::vector<FileInfo> FileManager::listDirectory(const std::string& path) {
    std::vector<FileInfo> result;

    if (!isMounted()) {
        ESP_LOGE(TAG, "SD no montada");
        return result;
    }

    std::string target_path = path.empty() ? current_path_ : path;

    DIR* dir = opendir(target_path.c_str());
    if (!dir) {
        ESP_LOGE(TAG, "Error abriendo directorio: %s", target_path.c_str());
        return result;
    }

    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        // Skip . y ..
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        FileInfo info;
        info.name = entry->d_name;
        info.path = target_path + "/" + entry->d_name;

        struct stat st;
        if (stat(info.path.c_str(), &st) == 0) {
            info.size = st.st_size;
            info.modified_time = st.st_mtime;

            if (S_ISDIR(st.st_mode)) {
                info.type = FileType::DIRECTORY;
            } else {
                std::string ext = getFileExtension(info.name);
                info.type = detectFileType(info.name, ext);
            }
        }

        result.push_back(info);
    }

    closedir(dir);

    // Ordenar: directorios primero, luego archivos
    std::sort(result.begin(), result.end(),
        [](const FileInfo& a, const FileInfo& b) {
            if (a.is_dir() && !b.is_dir()) return true;
            if (!a.is_dir() && b.is_dir()) return false;
            return a.name < b.name;
        });

    return result;
}

FileResult FileManager::createFile(const std::string& name, const std::string& content) {
    if (!isMounted()) return FileResult::ERROR_NOT_INITIALIZED;

    std::string path = current_path_ + "/" + name;

    FILE* f = fopen(path.c_str(), "w");
    if (!f) {
        ESP_LOGE(TAG, "Error creando archivo: %s", path.c_str());
        return FileResult::ERROR_IO;
    }

    if (!content.empty()) {
        fputs(content.c_str(), f);
    }

    fclose(f);

    updateSpaceInfo();
    return FileResult::SUCCESS;
}

FileResult FileManager::createDirectory(const std::string& name) {
    if (!isMounted()) return FileResult::ERROR_NOT_INITIALIZED;

    std::string path = current_path_ + "/" + name;

    if (mkdir(path.c_str(), 0755) != 0) {
        ESP_LOGE(TAG, "Error creando directorio: %s", path.c_str());
        return FileResult::ERROR_IO;
    }

    return FileResult::SUCCESS;
}

FileResult FileManager::deleteFile(const std::string& path) {
    if (!isMounted()) return FileResult::ERROR_NOT_INITIALIZED;

    if (unlink(path.c_str()) != 0) {
        ESP_LOGE(TAG, "Error borrando archivo: %s", path.c_str());
        return FileResult::ERROR_IO;
    }

    updateSpaceInfo();
    return FileResult::SUCCESS;
}

FileResult FileManager::deleteDirectory(const std::string& path) {
    if (!isMounted()) return FileResult::ERROR_NOT_INITIALIZED;

    // Borrar recursivamente
    // TODO: Implementar borrado recursivo

    if (rmdir(path.c_str()) != 0) {
        ESP_LOGE(TAG, "Error borrando directorio: %s", path.c_str());
        return FileResult::ERROR_IO;
    }

    return FileResult::SUCCESS;
}

FileResult FileManager::rename(const std::string& old_path, const std::string& new_name) {
    if (!isMounted()) return FileResult::ERROR_NOT_INITIALIZED;

    std::string new_path = current_path_ + "/" + new_name;

    if (std::rename(old_path.c_str(), new_path.c_str()) != 0) {
        ESP_LOGE(TAG, "Error renombrando: %s -> %s", old_path.c_str(), new_path.c_str());
        return FileResult::ERROR_IO;
    }

    return FileResult::SUCCESS;
}

FileResult FileManager::copy(const std::string& src, const std::string& dst) {
    if (!isMounted()) return FileResult::ERROR_NOT_INITIALIZED;

    // Leer archivo origen
    std::string content = readFile(src);
    if (content.empty() && exists(src)) {
        // Archivo vacío o error
    }

    // Escribir destino
    FILE* f = fopen(dst.c_str(), "w");
    if (!f) {
        return FileResult::ERROR_IO;
    }

    fputs(content.c_str(), f);
    fclose(f);

    updateSpaceInfo();
    return FileResult::SUCCESS;
}

FileResult FileManager::move(const std::string& src, const std::string& dst) {
    if (!isMounted()) return FileResult::ERROR_NOT_INITIALIZED;

    if (std::rename(src.c_str(), dst.c_str()) != 0) {
        // Si falla (diferente filesystem), hacer copy + delete
        FileResult result = copy(src, dst);
        if (result == FileResult::SUCCESS) {
            deleteFile(src);
        }
        return result;
    }

    return FileResult::SUCCESS;
}

std::string FileManager::readFile(const std::string& path) {
    std::string content;

    if (!isMounted()) return content;

    FILE* f = fopen(path.c_str(), "r");
    if (!f) {
        ESP_LOGE(TAG, "Error abriendo archivo: %s", path.c_str());
        return content;
    }

    // Obtener tamaño
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);

    if (size > 0) {
        content.resize(size);
        fread(&content[0], 1, size, f);
    }

    fclose(f);
    return content;
}

FileResult FileManager::writeFile(const std::string& path, const std::string& content) {
    if (!isMounted()) return FileResult::ERROR_NOT_INITIALIZED;

    FILE* f = fopen(path.c_str(), "w");
    if (!f) {
        ESP_LOGE(TAG, "Error abriendo para escritura: %s", path.c_str());
        return FileResult::ERROR_IO;
    }

    fputs(content.c_str(), f);
    fclose(f);

    updateSpaceInfo();
    return FileResult::SUCCESS;
}

FileResult FileManager::appendFile(const std::string& path, const std::string& content) {
    if (!isMounted()) return FileResult::ERROR_NOT_INITIALIZED;

    FILE* f = fopen(path.c_str(), "a");
    if (!f) {
        ESP_LOGE(TAG, "Error abriendo para append: %s", path.c_str());
        return FileResult::ERROR_IO;
    }

    fputs(content.c_str(), f);
    fclose(f);

    updateSpaceInfo();
    return FileResult::SUCCESS;
}

bool FileManager::exists(const std::string& path) {
    struct stat st;
    return stat(path.c_str(), &st) == 0;
}

FileInfo FileManager::getFileInfo(const std::string& path) {
    FileInfo info;
    info.path = path;

    size_t pos = path.find_last_of('/');
    if (pos != std::string::npos) {
        info.name = path.substr(pos + 1);
    } else {
        info.name = path;
    }

    struct stat st;
    if (stat(path.c_str(), &st) == 0) {
        info.size = st.st_size;
        info.modified_time = st.st_mtime;

        if (S_ISDIR(st.st_mode)) {
            info.type = FileType::DIRECTORY;
        } else {
            std::string ext = getFileExtension(info.name);
            info.type = detectFileType(info.name, ext);
        }
    }

    return info;
}

FileType FileManager::getFileType(const std::string& path) {
    FileInfo info = getFileInfo(path);
    return info.type;
}

std::string FileManager::getFileExtension(const std::string& path) {
    size_t pos = path.find_last_of('.');
    if (pos != std::string::npos && pos > 0) {
        return path.substr(pos + 1);
    }
    return "";
}

std::string FileManager::formatSize(size_t bytes) const {
    char buf[32];

    if (bytes < 1024) {
        snprintf(buf, sizeof(buf), "%zu B", bytes);
    } else if (bytes < 1024 * 1024) {
        snprintf(buf, sizeof(buf), "%.1f KB", bytes / 1024.0);
    } else if (bytes < 1024 * 1024 * 1024) {
        snprintf(buf, sizeof(buf), "%.1f MB", bytes / (1024.0 * 1024.0));
    } else {
        snprintf(buf, sizeof(buf), "%.2f GB", bytes / (1024.0 * 1024.0 * 1024.0));
    }

    return std::string(buf);
}

FileResult FileManager::formatCard() {
    if (!isMounted()) return FileResult::ERROR_NOT_INITIALIZED;

    ESP_LOGW(TAG, "Formateando SD card...");

    // TODO: Implementar formateo con verify
    // esp_vfs_fat_sdmmc_format(...)

    return FileResult::SUCCESS;
}

std::string FileManager::getConfigPath() const {
    return std::string(mount_point_) + "/cardputer/config";
}

std::string FileManager::getIconsPath() const {
    return std::string(mount_point_) + "/cardputer/icons";
}

std::string FileManager::getIRPath() const {
    return std::string(mount_point_) + "/cardputer/ir";
}

std::string FileManager::getWordlistsPath() const {
    return std::string(mount_point_) + "/cardputer/wordlists";
}

void FileManager::updateSpaceInfo() {
    // TODO: Obtener espacio real del filesystem
    // Por ahora, placeholder
}

void FileManager::createDirectoryStructure() {
    // Crear directorios base
    const char* dirs[] = {
        "/sd/cardputer",
        "/sd/cardputer/config",
        "/sd/cardputer/icons",
        "/sd/cardputer/icons/weather",
        "/sd/cardputer/icons/youtube",
        "/sd/cardputer/icons/ui",
        "/sd/cardputer/ir",
        "/sd/cardputer/wordlists",
        "/sd/cardputer/logs",
    };

    for (size_t i = 0; i < sizeof(dirs) / sizeof(dirs[0]); i++) {
        struct stat st;
        if (stat(dirs[i], &st) != 0) {
            mkdir(dirs[i], 0755);
            ESP_LOGI(TAG, "Directorio creado: %s", dirs[i]);
        }
    }
}

FileType FileManager::detectFileType(const std::string& name, const std::string& extension) {
    if (extension == "json" || extension == "conf" || extension == "config") {
        return FileType::CONFIG;
    } else if (extension == "txt" || extension == "md") {
        return FileType::TEXT;
    } else if (extension == "png" || extension == "jpg" || extension == "bmp") {
        return FileType::IMAGE;
    } else if (extension == "bin" || extension == "dat") {
        return FileType::BINARY;
    }

    return FileType::FILE;
}

} // namespace files
