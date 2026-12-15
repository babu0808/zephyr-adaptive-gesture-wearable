cmake_minimum_required(VERSION 3.20)

project(adaptive_gesture_wearable_host_tests C)

enable_testing()

add_executable(test_gesture_features
    gesture_features/test_gesture_features.c
    ../app/src/gesture_features.c
)
target_include_directories(test_gesture_features PRIVATE
    ../app/include
)
target_link_libraries(test_gesture_features PRIVATE m)

add_executable(test_gesture_classifier
    gesture_classifier/test_gesture_classifier.c
    ../app/src/gesture_classifier.c
)
target_include_directories(test_gesture_classifier PRIVATE
    ../app/include
)

add_executable(test_signal_processing
    signal_processing/test_signal_processing.c
    ../app/src/signal_processing.c
)
target_include_directories(test_signal_processing PRIVATE
    ../app/include
)
target_link_libraries(test_signal_processing PRIVATE m)

add_executable(test_gesture_window
    gesture_window_test.c
    ../app/src/gesture_window.c
)
target_include_directories(test_gesture_window PRIVATE
    ../app/include
)

add_executable(test_gesture_deduplicator
    deduplication/test_gesture_deduplicator.c
    ../app/src/gesture_deduplicator.c
)
target_include_directories(test_gesture_deduplicator PRIVATE
    ../app/include
)

add_executable(test_hmi_actions
    hmi_actions/test_hmi_actions.c
    ../app/src/hmi_actions.c
)
target_include_directories(test_hmi_actions PRIVATE
    ../app/include
)

add_test(NAME gesture_features COMMAND test_gesture_features)
add_test(NAME gesture_classifier COMMAND test_gesture_classifier)
add_test(NAME signal_processing COMMAND test_signal_processing)
add_test(NAME gesture_window COMMAND test_gesture_window)
add_test(NAME gesture_deduplicator COMMAND test_gesture_deduplicator)
add_test(NAME hmi_actions COMMAND test_hmi_actions)
