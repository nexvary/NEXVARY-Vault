foreach(file CMakeLists.txt src/CMakeLists.txt)
    file(READ "${file}" contents)
    string(REPLACE "CMAKE_SOURCE_DIR" "PROJECT_SOURCE_DIR" contents "${contents}")
    string(REPLACE "CMAKE_BINARY_DIR" "PROJECT_BINARY_DIR" contents "${contents}")
    file(WRITE "${file}" "${contents}")
endforeach()

# The vault session is single-threaded; a nested event loop here would permit
# a workstation-lock callback to interleave with a storage transaction.
file(READ src/format/Kdbx4Reader.cpp reader)
set(async "AsyncTask::runAndWaitForFuture([&] { return db->setKey(key, false, false); })")
string(FIND "${reader}" "${async}" location)
if(location LESS 0)
    message(FATAL_ERROR "Pinned KeePassXC reader changed; review the integration")
endif()
string(REPLACE "${async}" "db->setKey(key, false, false)" reader "${reader}")
set(end [[
    if (xmlReader.hasError()) {
        raiseError(xmlReader.errorString());
        return false;
    }

    return true;
]])
set(checked [[
    if (xmlReader.hasError()) {
        raiseError(xmlReader.errorString());
        return false;
    }

    // Read through the authenticated end marker before accepting the XML.
    char tail = 0;
    qint64 remaining;
    do {
        remaining = cipherStream.read(&tail, 1);
    } while (remaining > 0);
    if (remaining < 0 || !hmacStream.atEnd()) {
        raiseError(tr("Invalid authenticated end of KDBX payload."));
        return false;
    }
    return true;
]])
string(FIND "${reader}" "${end}" location)
if(location LESS 0)
    message(FATAL_ERROR "Pinned KeePassXC reader changed; review end-of-stream validation")
endif()
string(REPLACE "${end}" "${checked}" reader "${reader}")
file(WRITE src/format/Kdbx4Reader.cpp "${reader}")
