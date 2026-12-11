^^^^^^^^^^^^^^^^^^^^^^^^^
Changelog for package rcl
^^^^^^^^^^^^^^^^^^^^^^^^^

10.6.3 (2026-12-11)
-------------------
* Fix unaligned size_t load in get_type_hash_hashmap_key (`#1378 <https://github.com/ros2/rcl/issues/1378>`_)
  rosidl_type_hash_t.value follows the version byte, so it is not
  guaranteed to be aligned for a size_t load. UBSan reports a
  misaligned load in get_type_hash_hashmap_key() during node/rosout
  initialization. Copy the first sizeof(size_t) bytes into a properly
  aligned local with memcpy instead of casting the byte array.
  Fixes `#1367 <https://github.com/ros2/rcl/issues/1367>`_
* Only mock imported functions in test_logging_rosout_cleanup_error (`#1375 <https://github.com/ros2/rcl/issues/1375>`_)
  * Only mock imported functions in test_logging_rosout_cleanup_error
  The test patched rcl_node_type_cache_unregister_type and
  rcl_publisher_fini in rcl itself.  On Windows, Mimick can only patch
  functions that a library imports, so creating those mocks aborted the
  test on every RMW implementation.
  Inject the failures without patching calls within rcl:
  - Make the type-cache update fail through rcutils_hash_map_set.  A
  second publisher of the Log type keeps the type registered, so that
  releasing the rosout publisher updates the entry instead of removing
  it.
  - Count rmw_destroy_publisher calls instead of rcl_publisher_fini calls.
  - Make rcl_publisher_fini fail before it releases anything by handing
  it an invalid node.
  Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>
  * Look up the real functions in test_logging_rosout_cleanup_error
  The mocks in this test call the function that they replace, through a
  pointer to that function taken in the test executable.  In an
  executable that is not position independent, such a pointer refers to
  the PLT entry of the executable, which Mimick patches as well.  Calling
  it from within the mock then recurses until the stack overflows, which
  made the test crash on RHEL.
  Look the functions up in the libraries that define them instead.
  Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>
  * Find the RMW library when rcl links against a single RMW
  When rmw_implementation is built with
  RMW_IMPLEMENTATION_DISABLE_RUNTIME_SELECTION, there is no
  rmw_implementation library: rcl links against the RMW implementation
  directly.  Look rmw_destroy_publisher up in that library in that case.
  Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>
  ---------
  Co-authored-by: Claude Fable 5.2 <noreply@anthropic.com>
* Contributors: Chris Lalancette, SIDDARTHA REDDY

10.6.2 (2026-12-04)
-------------------
* Invalidate released rosout publishers after finalization errors (`#1373 <https://github.com/ros2/rcl/issues/1373>`_)
* Free the resolved name when finalizing the substitution map fails (`#1369 <https://github.com/ros2/rcl/issues/1369>`_)
* Fix leaks in rcl_wait_set_init and rcl_wait_set_resize on allocation failure (`#1370 <https://github.com/ros2/rcl/issues/1370>`_)
* Contributors: Michael Carroll, charleysaintNV

10.6.1 (2026-11-30)
-------------------
* Remove support for deprecated remap rules outside of --ros-args (`#1365 <https://github.com/ros2/rcl/issues/1365>`_)
* Make rcl_send_response take a const response (`#1358 <https://github.com/ros2/rcl/issues/1358>`_)
* Contributors: Christophe Bedard, Tomoya Fujita

10.6.0 (2026-11-10)
-------------------
* Add rcl_timer_set_on_schedule_change_callback (`#1352 <https://github.com/ros2/rcl/issues/1352>`_)
* Filter test_guard_condition memory checks to librcl, like test_node (`#1357 <https://github.com/ros2/rcl/issues/1357>`_)
* Allow the OS wait to return slightly early in no_wakeup_on_override_timer. (`#1356 <https://github.com/ros2/rcl/issues/1356>`_)
* Contributors: Chris Lalancette, Michael Carroll, yadunund

10.5.3 (2026-11-03)
-------------------
* Fixed warning (`#1350 <https://github.com/ros2/rcl//issues/1350>`_)
* Include what you use (`#1334 <https://github.com/ros2/rcl//issues/1334>`_)
* Remove rmw_fastrtps_dynamic_cpp (`#1349 <https://github.com/ros2/rcl//issues/1349>`_)
* Use ament_ros_defaults for language standards (`#1347 <https://github.com/ros2/rcl//issues/1347>`_)
* Delete old-style ament_export_include_directories() and ament_export_libraries() calls (`#1342 <https://github.com/ros2/rcl//issues/1342>`_)
* Fix loop in 'test_two_timers*' tests (`#1338 <https://github.com/ros2/rcl//issues/1338>`_)
* Use the SPDX identifier Apache-2.0 in package.xml license tags (`#1339 <https://github.com/ros2/rcl//issues/1339>`_)
* Contributors: Alejandro Hernández Cordero, Christophe Bedard, David Laseca Perez, Dennis Lanov, Francois Gonothi Toure, Michael Carroll

10.5.2 (2026-08-31)
-------------------
* Fix deprecated atomic initialization (`#1332 <https://github.com/ros2/rcl/issues/1332>`_)
* use C++ 20 in default. (`#1322 <https://github.com/ros2/rcl/issues/1322>`_)
* Contributors: Maurice Alexander Purnawan, Tomoya Fujita

10.5.1 (2026-05-22)
-------------------
* add rcl_publisher/subscription_event_type_is_supported(). (`#1317 <https://github.com/ros2/rcl/issues/1317>`_)
* Contributors: Tomoya Fujita

10.5.0 (2026-05-07)
-------------------
* cleanup headers (`#1318 <https://github.com/ros2/rcl/issues/1318>`_)
* Added check for double usage of entities in rcl_waitset (`#1206 <https://github.com/ros2/rcl/issues/1206>`_)
* Contributors: Alejandro Hernández Cordero, Janosch Machowinski

10.4.3 (2026-04-14)
-------------------

* Preserve ``rmw_create_node`` error state in ``rcl_node_init`` by using ``RCL_EXPECT_ERROR_IS_SET`` (`#1313 <https://github.com/ros2/rcl/issues/1313>`_)
* Remove clang warnings (`#1315 <https://github.com/ros2/rcl/issues/1315>`_)
* Add RCL_EXPECT_ERROR_IS_SET macro (`#1312 <https://github.com/ros2/rcl/issues/1312>`_)

* Contributors: Akihiko Komada, Alejandro Hernández Cordero, Shane Loretz

10.4.2 (2026-04-09)
-------------------
* Improved documentation of rcl_XYZ_set_on_new_XYZ_callback (`#1289 <https://github.com/ros2/rcl/issues/1289>`_)
* Add rcl_subscription_options_set_acceptable_buffer_backends with proper lifetime management (`#1308 <https://github.com/ros2/rcl/issues/1308>`_)
* Added tracepoint to rcl_take_loaned_message (`#1300 <https://github.com/ros2/rcl/issues/1300>`_)
* Apply change from "Use new aggregate rosidl target instead of _TARGETS (`#1302 <https://github.com/ros2/rcl/issues/1302>`_)" on some leftovers (`#1309 <https://github.com/ros2/rcl/issues/1309>`_)
* Contributors: Alexis Tsogias, CY Chen, Oren Bell PhD, Rushhaank Sahay

10.4.1 (2026-03-24)
-------------------
* Remove the check for content filter support at the RCL layer (`#1304 <https://github.com/ros2/rcl/issues/1304>`_)
* Use new aggregate rosidl target instead of _TARGETS (`#1302 <https://github.com/ros2/rcl/issues/1302>`_)
* Contributors: Barry Xu, Emerson Knapp

10.4.0 (2026-03-20)
-------------------
* Add API for client libraries to set action server goal expiration callbacks (`#1295 <https://github.com/ros2/rcl/issues/1295>`_)
* Fujitatomoya/improve rcl test graph (`#1296 <https://github.com/ros2/rcl/issues/1296>`_)
* Add content filtering support check for subscriptions (`#1293 <https://github.com/ros2/rcl/issues/1293>`_)
* Contributors: Barry Xu, Skyler Medeiros, Tomoya Fujita

10.3.2 (2026-03-07)
-------------------

10.3.1 (2026-02-09)
-------------------

10.3.0 (2026-01-29)
-------------------
* rcl_logging_implementation package support. (`#1276 <https://github.com/ros2/rcl/issues/1276>`_)
* Contributors: Tomoya Fujita

10.2.7 (2026-01-19)
-------------------
* Remove default from switch with enum, so that compiler warns. (`#1278 <https://github.com/ros2/rcl/issues/1278>`_)
* Contributors: Tomoya Fujita

10.2.6 (2025-11-17)
-------------------
* Add clients servers info (`#1161 <https://github.com/ros2/rcl/issues/1161>`_)
* Fix REP url locations (`#1271 <https://github.com/ros2/rcl/issues/1271>`_)
* Contributors: Minju, Lee, Tim Clephas

10.2.5 (2025-10-21)
-------------------
* rcl_logging_allocator_initialize() support. (`#1049 <https://github.com/ros2/rcl/issues/1049>`_)
* Contributors: Sai Kishor Kothakota, Tomoya Fujita

10.2.4 (2025-09-30)
-------------------
* Fix typos: occurrs->occurs, successfull->successful (`#1259 <https://github.com/ros2/rcl/issues/1259>`_)
* Refer to 'the middleware' and not 'the DDS implementation' in doc (`#1260 <https://github.com/ros2/rcl/issues/1260>`_)
* Switch to isolated testing via rmw_test_fixture (`#1251 <https://github.com/ros2/rcl/issues/1251>`_)
* Contributors: Christophe Bedard, yadunund

10.2.3 (2025-07-29)
-------------------
* Fix Cmake deprecation (`#1249 <https://github.com/ros2/rcl/issues/1249>`_)
* Contributors: mosfet80

10.2.2 (2025-06-23)
-------------------
* Assert HistoryQoS in test_info_by_topic (`#1242 <https://github.com/ros2/rcl//issues/1242>`_)
* Add a test for the subscription option 'ignore_local_publications' (`#1239 <https://github.com/ros2/rcl//issues/1239>`_)
* Contributors: Barry Xu, Mario Domínguez López

10.2.1 (2025-05-30)
-------------------
* remove unnecessary test_with_localhost_only. (`#1238 <https://github.com/ros2/rcl/issues/1238>`_)
* Address memory leaks in rcl test_timer_init_state (`#1236 <https://github.com/ros2/rcl/issues/1236>`_)
* Removed unused nondefault_qos_profile (`#1233 <https://github.com/ros2/rcl/issues/1233>`_)
* Removed unused functions (`#1230 <https://github.com/ros2/rcl/issues/1230>`_)
* remove rcl_qos_profile_rosout_default. (`#1225 <https://github.com/ros2/rcl/issues/1225>`_)
* remove rmw_connext from test. (`#1226 <https://github.com/ros2/rcl/issues/1226>`_)
* Contributors: Alejandro Hernández Cordero, Michael Orlov, Tomoya Fujita

10.2.0 (2025-04-25)
-------------------
* Fix a dangling pointer discovered by a fresh Clang (`#1222 <https://github.com/ros2/rcl/issues/1222>`_)
* Contributors: Alexander Kornienko

10.1.0 (2025-04-04)
-------------------
* Set envars to run tests with rmw_zenoh_cpp with multicast discovery (`#1218 <https://github.com/ros2/rcl/issues/1218>`_)
* Fix typo in message header include in doc (`#1219 <https://github.com/ros2/rcl/issues/1219>`_)
* use rmw_event_type_is_supported (`#1214 <https://github.com/ros2/rcl/issues/1214>`_)
* No need to add public symbol visibility macros in implementation. (`#1213 <https://github.com/ros2/rcl/issues/1213>`_)
* Add new interfaces to enable intropsection for action (`#1207 <https://github.com/ros2/rcl/issues/1207>`_)
* Use FASTDDS_DEFAULT_PROFILES_FILE instead. (`#1211 <https://github.com/ros2/rcl/issues/1211>`_)
* Relieve timer test period not to miss the cycle. (`#1209 <https://github.com/ros2/rcl/issues/1209>`_)
* Contributors: Alejandro Hernández Cordero, Barry Xu, Christophe Bedard, Tomoya Fujita, yadunund

10.0.2 (2025-01-31)
-------------------
* fix(rcl_action): Allow to pass the timer to action during initialization (`#1201 <https://github.com/ros2/rcl/issues/1201>`_)
  * fix(timer): Use impl pointer in jump callback
  The interface description does not explicitly state that a
  rcl_timer_t may not be copied around. Therefore users may do this.
  By using a known never changing pointer in the callbacks, we avoid
  segfaults, even if the 'user' decides to copy the rcl_timer_t around.
* move qos_profile_rosout_default to rmw. (`#1195 <https://github.com/ros2/rcl/issues/1195>`_)
* Update example usage for rcl_wait_set_init to pass correct number of args (`#1204 <https://github.com/ros2/rcl/issues/1204>`_)
* Clean up error handling in many rcl{_action,_lifecycle} codepaths (`#1202 <https://github.com/ros2/rcl/issues/1202>`_)
  * Shorten the delay in test_action_server setup.
  Instead of waiting 250ms between setting up 10 goals
  (for at least 2.5 seconds), just wait 100ms which reduces
  this to 1 second.
  * Small style cleanups in test_action_server.cpp
  * Reset the error in rcl_node_type_cache_register_type().
  That is, if rcutils_hash_map_set() fails, it sets its
  own error, so overriding it with our own will cause a
  warning to print.  Make sure to clear it before setting
  our own.
  * Only unregister a clock jump callback if we have installed it.
  This avoids a warning on cleanup in rcl_timer_init2.
  * Record the return value from rcl_node_type_cache_register_type.
  Otherwise, in a failure situation we set the error but we
  actually return RCL_RET_OK to the upper layers, which is
  odd.
  * Get rid of completely unnecessary return value translation.
  This generated code was translating an RCL error to an
  RCL error, which doesn't make much sense.  Just remove
  the duplicate code.
  * Use the rcl_timer_init2 functionality to start the timer disabled.
  Rather than starting it enabled, and then immediately
  canceling it.
  * Don't overwrite the error from rcl_action_goal_handle_get_info()
  It already sets the error, so rcl_action_server_goal_exists()
  should not set it again.
  * Reset errors before setting new ones when checking action validity
  That way we avoid an ugly warning in the error paths.
  * Move the copying of the options earlier in rcl_subscription_init.
  That way when we go to cleanup in the "fail" case, the
  options actually exist and are valid.  This avoids an
  ugly warning during cleanup.
  * Make sure to set the error on failure of rcl_action_get\_##_service_name
  This makes it match the generated code for the action_client.
  * Reset the errors during RCUTILS_FAULT_INJECTION testing.
  That way subsequent failures won't print out ugly error
  strings.
  * Make sure to return errors in _rcl_parse_resource_match .
  That is, if rcl_lexer_lookahead2_expect() returns an error,
  we should pass that along to higher layers rather than
  just ignoring it.
  * Don't overwrite error by rcl_validate_enclave_name.
  It leads to ugly warnings.
  * Add acomment that rmw_validate_namespace_with_size sets the error
  * Make sure to reset error in rcl_node_type_cache_init.
  Otherwise we get a warning about overwriting the error
  from rcutils_hash_map_init.
  * Conditionally set error message in rcl_publisher_is_valid.
  Only when rcl_context_is_valid doesn't set the error.
  * Don't overwrite error from rcl_node_get_logger_name.
  It already sets the error in the failure case.
  * Make sure to reset errors when testing network flow endpoints.
  That's because some of the RMW implementations may not support
  this feature, and thus set errors.
  * Make sure to reset errors in rcl_expand_topic_name.
  That way we can set more useful errors for the upper
  layers.
  * Cleanup wait.c error handling.
  In particular, make sure to not overwrite errors as we
  get into error-handling paths, which should clean up
  warnings we get.
  * Make sure to reset errors in rcl_lifecycle tests.
  That way we won't get ugly "overwritten" warnings on
  subsequent tests.
  ---------
* Contributors: Chris Lalancette, Janosch Machowinski, Tomoya Fujita, yadunund

10.0.1 (2024-11-20)
-------------------
* Make the event skipping more generic. (`#1197 <https://github.com/ros2/rcl/issues/1197>`_)
* Heavy cleanup of test_events.cpp. (`#1196 <https://github.com/ros2/rcl/issues/1196>`_)
* Contributors: Chris Lalancette

10.0.0 (2024-10-03)
-------------------
* Cleanup test_graph.cpp. (`#1193 <https://github.com/ros2/rcl/issues/1193>`_)
* Expect a minimum of two nodes to be alive in test_graph (`#1192 <https://github.com/ros2/rcl/issues/1192>`_)
* escalate RCL_RET_ACTION_xxx to 40XX. (`#1191 <https://github.com/ros2/rcl/issues/1191>`_)
* Fix NULL allocator and racy condition. (`#1188 <https://github.com/ros2/rcl/issues/1188>`_)
* Properly initialize the char array used in type hash calculations. (`#1182 <https://github.com/ros2/rcl/issues/1182>`_)
* Increased timeouts (`#1181 <https://github.com/ros2/rcl/issues/1181>`_)
* Skip some event tests on rmw_zenoh (`#1180 <https://github.com/ros2/rcl/issues/1180>`_)
* doc: rcl_logging_spdlog is the default impl. (`#1177 <https://github.com/ros2/rcl/issues/1177>`_)
* Update wait.h documentation for rcl_wait (`#1176 <https://github.com/ros2/rcl/issues/1176>`_)
* Change the starting time of the goal expiration timeout (`#1121 <https://github.com/ros2/rcl/issues/1121>`_)
* Contributors: Alejandro Hernández Cordero, Barry Xu, Chris Lalancette, Felix Penzlin, Tomoya Fujita, Yadu

9.4.1 (2024-07-29)
------------------
* Removed deprecated localhost_only (`#1169 <https://github.com/ros2/rcl/issues/1169>`_)
* Fix typo in rcl_validate_enclave_name_with_size() doc (`#1168 <https://github.com/ros2/rcl/issues/1168>`_)
* Removed deprecated rcl_init_timer() (`#1167 <https://github.com/ros2/rcl/issues/1167>`_)
* Cleanup test_count_matched test to handle non-DDS RMWs (`#1164 <https://github.com/ros2/rcl/issues/1164>`_)
  * Make check_state a class method in test_count_matched.
  This allows us to pass fewer parameters into each
  each invocation, and allows us to hide some more of
  the implementation inside the class.
  * Rename "ops" to "opts" in test_count_matched.
  It just better reflects what these structures are.
  * Cleanup pub/subs with a scope_exit in test_count_matched.
  This just ensures that they are always cleaned up, even
  if we exit early.  Note that we specifically do *not*
  use it for test_count_matched_functions, since the cleanup
  is intentionally interleaved with other tests.
  * Check with the RMW layer to see whether QoS is compatible.
  Some RMWs may have different compatibility than DDS, so
  check with the RMW layer to see what we should expect for
  the number of publishers and subscriptions.
* Contributors: Alejandro Hernández Cordero, Chris Lalancette, Christophe Bedard

9.4.0 (2024-06-17)
------------------
* Add mechanism to disable workaround for dependency groups (`#1151 <https://github.com/ros2/rcl/issues/1151>`_)
* remap_impl: minor typo (`#1158 <https://github.com/ros2/rcl/issues/1158>`_)
* Fix up rmw_cyclonedds timestamp testing. (`#1156 <https://github.com/ros2/rcl/issues/1156>`_)
* Add 'mimick' label to tests which use Mimick (`#1152 <https://github.com/ros2/rcl/issues/1152>`_)
* Contributors: Chris Lalancette, G.A. vd. Hoorn, Scott K Logan

9.3.0 (2024-04-26)
------------------
* Fixed warnings - strict-prototypes (`#1148 <https://github.com/ros2/rcl/issues/1148>`_)
* Contributors: Alejandro Hernández Cordero

9.2.1 (2024-04-16)
------------------
* chore: Minor style improvements (`#1147 <https://github.com/ros2/rcl/issues/1147>`_)
  Co-authored-by: Janosch Machowinski <J.Machowinski@cellumation.com>
* improved rcl_wait in the area of timeout computation and spurious wakeups (`#1146 <https://github.com/ros2/rcl/issues/1146>`_)
  Added special handling for timers with a clock that has time override
  enabled. For these timer we should not compute a timeout, as the waitset
  is waken up by the associated guard condition.
  Before this change, the waitset could wait up, because of an expected ready
  timer, that was acutally not ready, as the time update to the ROS_TIME had
  not yet arrived.
* Add tracepoint for publish_serialized_publish (`#1136 <https://github.com/ros2/rcl/issues/1136>`_)
  * Add tracepoint for publish_serialized_publish
  * Add: tracepoint for rcl_take_serialized_message
  ---------
* Revert "improved rcl_wait in the area of timeout computation and spurious wakeups (`#1135 <https://github.com/ros2/rcl/issues/1135>`_)" (`#1142 <https://github.com/ros2/rcl/issues/1142>`_)
  This reverts commit 3c6c5dc47dac23d70722a60b2c0a387d2e71b71d.
* improved rcl_wait in the area of timeout computation and spurious wakeups (`#1135 <https://github.com/ros2/rcl/issues/1135>`_)
  * feat: Allow usage of rcl_timer_clock with const rcl_timer_t*
  * fix: Fixed purious wake-ups on ROS_TIME timers with ROS_TIME enabled
  Added special handling for timers with a clock that has time override
  enabled. For theses timer we should not compute a timeout, as the waitset
  is waken up by the associated guard condition.
  Before this change, the waitset could wait up, because of an expected ready
  timer, that was acutally not ready, as the time update to the ROS_TIME had
  not yet arrived.
  * feat: Added rcl_timer_get_next_call_time
  * fix(rcl_wait): Improved timeout computation in case of many timers
  This commit changes the computation of the timer timeout, to be more
  precise, in the case, of many registered timers.
  ---------
  Co-authored-by: Janosch Machowinski <j.machowinski@nospam.org>
* Generate version header using ament_generate_version_header(..) (`#1141 <https://github.com/ros2/rcl/issues/1141>`_)
* Contributors: Chris Lalancette, G.A. vd. Hoorn, h-suzuki-isp, jmachowinski

9.2.0 (2024-03-28)
------------------
* Add rcl_timer_call_with_info function that retrieves the expected and the actual timer trigger times (`#1113 <https://github.com/ros2/rcl/issues/1113>`_)
  Co-authored-by: Alexis Tsogias <a.tsogias@cellumation.com>
  Co-authored-by: Michael Carroll <carroll.michael@gmail.com>
  Co-authored-by: Tomoya Fujita <Tomoya.Fujita@sony.com>
* document out parameters for rcl_get_node_names and rcl_get_node_names_with_enclaves (`#1137 <https://github.com/ros2/rcl/issues/1137>`_)
  * document out params for rcl_get_node_names
  Co-authored-by: Chris Lalancette <clalancette@gmail.com>
* Cleanups for uncrustify 0.78. (`#1134 <https://github.com/ros2/rcl/issues/1134>`_)
  Mostly this is expanding macros, as this is just easier
  to read anyway.  But we also mark one section as INDENT-OFF.
* Re-order rcl_logging_interface include (`#1133 <https://github.com/ros2/rcl/issues/1133>`_)
* Remove unnecessary macros. (`#1132 <https://github.com/ros2/rcl/issues/1132>`_)
  These really don't add anything, and allows us to
  avoid some changes in macro formatting between Ubuntu
  22.04 and Ubuntu 24.04.
* Update quality declaration documents (`#1131 <https://github.com/ros2/rcl/issues/1131>`_)
* Contributors: Chris Lalancette, Christophe Bedard, Felix Penzlin, jmachowinski

9.1.0 (2024-01-24)
------------------
* add unit tests for --log-file-name argument. (`#1130 <https://github.com/ros2/rcl/issues/1130>`_)
* support `--log-file-name` to ros args. (`#1127 <https://github.com/ros2/rcl/issues/1127>`_)
* Contributors: Tomoya Fujita

9.0.0 (2023-12-26)
------------------
* Make sure to disable a test_node test on RHEL. (`#1124 <https://github.com/ros2/rcl/issues/1124>`_)
* remove static function rcl_ret_from_rcutils_ret(). (`#1122 <https://github.com/ros2/rcl/issues/1122>`_)
* Remove AMENT_DEPENDENCIES from rcl_add_custom_gtest. (`#1119 <https://github.com/ros2/rcl/issues/1119>`_)
* Remove unncecessary dependencies in tests (`#1114 <https://github.com/ros2/rcl/issues/1114>`_)
* a rosout publisher of a node might not exist (`#1115 <https://github.com/ros2/rcl/issues/1115>`_)
* Contributors: Chen Lihui, Chris Lalancette, Christopher Wecht, Tomoya Fujita

8.0.0 (2023-11-06)
------------------
* Set disable loan to on by default. (`#1110 <https://github.com/ros2/rcl/issues/1110>`_)
* Return service from node_type_description_service_init (`#1112 <https://github.com/ros2/rcl/issues/1112>`_)
* next_call_time will always be greater than now after calling rcl_timer_call. (`#1089 <https://github.com/ros2/rcl/issues/1089>`_)
* Contributors: Chris Lalancette, Michael Carroll, Thiemo Kohrt

7.3.0 (2023-10-09)
------------------
* Add rcl count clients, servicec & tests (`#1011 <https://github.com/ros2/rcl/issues/1011>`_)
* Improve the reliability of test_get_type_description_service. (`#1107 <https://github.com/ros2/rcl/issues/1107>`_)
* Contributors: Chris Lalancette, Minju, Lee

7.2.0 (2023-10-04)
------------------
* Remove most remaining uses of ament_target_dependencies. (`#1102 <https://github.com/ros2/rcl/issues/1102>`_)
* Just remove rcpputils::fs dependency (`#1105 <https://github.com/ros2/rcl/issues/1105>`_)
* Decouple rosout publisher init from node init. (`#1065 <https://github.com/ros2/rcl/issues/1065>`_)
* Cleanup the error handling in rcl_node_init. (`#1099 <https://github.com/ros2/rcl/issues/1099>`_)
* Fix a clang warning for suspicious string concatentation. (`#1101 <https://github.com/ros2/rcl/issues/1101>`_)
* add the link to the topic name rules. (`#1100 <https://github.com/ros2/rcl/issues/1100>`_)
* Contributors: Chris Lalancette, Kenta Yonekura, Tomoya Fujita

7.1.1 (2023-09-07)
------------------
* Cut down the amount of time for test_logging_rosout. (`#1098 <https://github.com/ros2/rcl/issues/1098>`_)
* Simplify local_namespace handling in rcl_node_init. (`#1097 <https://github.com/ros2/rcl/issues/1097>`_)
* Reduce the number of tests we run (`#1096 <https://github.com/ros2/rcl/issues/1096>`_)
* Adding duplicate node information (`#1088 <https://github.com/ros2/rcl/issues/1088>`_)
* Revamp the test_get_type_description_service. (`#1095 <https://github.com/ros2/rcl/issues/1095>`_)
* Cleanup network flow endpoints test. (`#1094 <https://github.com/ros2/rcl/issues/1094>`_)
* Reduce the failure timeout time for namespaces. (`#1093 <https://github.com/ros2/rcl/issues/1093>`_)
* Shorten wait time for a subscription not being ready. (`#1092 <https://github.com/ros2/rcl/issues/1092>`_)
* Contributors: Chris Lalancette, Lucas Wendland

7.1.0 (2023-08-21)
------------------
* rcl_send_response returns RCL_RET_TIMEOUT. (`#1048 <https://github.com/ros2/rcl/issues/1048>`_)
* Move test_namespace into the correct directory. (`#1087 <https://github.com/ros2/rcl/issues/1087>`_)
* Reset errors in tests to reduce warnings (`#1085 <https://github.com/ros2/rcl/issues/1085>`_)
* Cleanup error reporting in the type hash code. (`#1084 <https://github.com/ros2/rcl/issues/1084>`_)
* Instrument loaned message publication code path (`#1083 <https://github.com/ros2/rcl/issues/1083>`_)
* Contributors: Chris Lalancette, Christophe Bedard, Tomoya Fujita

7.0.0 (2023-07-11)
------------------
* Add `~/get_type_description` service (rep2011) (`#1052 <https://github.com/ros2/rcl/issues/1052>`_)
* Modifies timers API to select autostart state (`#1004 <https://github.com/ros2/rcl/issues/1004>`_)
* test publisher/subscription with the c/cpp typesupport for test_msgs::msg::array (`#1074 <https://github.com/ros2/rcl/issues/1074>`_)
* validation result should be used to print the error message. (`#1077 <https://github.com/ros2/rcl/issues/1077>`_)
* Contributors: Chen Lihui, Eloy Briceno, Hans-Joachim Krauch, Tomoya Fujita

6.3.0 (2023-06-12)
------------------
* improve error msg of `rcl_expand_topic_name` (`#1076 <https://github.com/ros2/rcl/issues/1076>`_)
* Use TRACETOOLS\_ prefix for tracepoint-related macros (`#1058 <https://github.com/ros2/rcl/issues/1058>`_)
* Contributors: Christophe Bedard, Eric W

6.2.0 (2023-06-07)
------------------
* fix comment (`#1073 <https://github.com/ros2/rcl/issues/1073>`_)
* localhost_only prevails auto discovery options if enabled. (`#1069 <https://github.com/ros2/rcl/issues/1069>`_)
* Avoid dynamic allocation of message before sending over rosout (`#1067 <https://github.com/ros2/rcl/issues/1067>`_)
* Contributors: Chen Lihui, Christopher Wecht, Tomoya Fujita

6.1.1 (2023-05-11)
------------------
* clarify `rcl_node_init` return code (`#1066 <https://github.com/ros2/rcl/issues/1066>`_)
* Contributors: Eric W

6.1.0 (2023-04-28)
------------------
* Fix a format-security warning when building with clang. (`#1064 <https://github.com/ros2/rcl/issues/1064>`_)
* Contributors: Chris Lalancette

6.0.1 (2023-04-18)
------------------
* fix flaky test (`#1063 <https://github.com/ros2/rcl/issues/1063>`_)
* Contributors: Chen Lihui

6.0.0 (2023-04-12)
------------------
* Add enable_type_description_service node option - API only (`#1060 <https://github.com/ros2/rcl/issues/1060>`_)
* Dynamic Subscription (BONUS: Allocators): rcl (`#1057 <https://github.com/ros2/rcl/issues/1057>`_)
* Runtime Interface Reflection: rcl (`#1025 <https://github.com/ros2/rcl/issues/1025>`_)
* [rcl] Improve handling of dynamic discovery  (`#1023 <https://github.com/ros2/rcl/issues/1023>`_)
* Use get_type_hash_func for typesupports (`#1055 <https://github.com/ros2/rcl/issues/1055>`_)
* publish for rosout topic multiple times to avoid flaky test (`#1054 <https://github.com/ros2/rcl/issues/1054>`_)
* Switch to target_link_libraries in rcl. (`#1051 <https://github.com/ros2/rcl/issues/1051>`_)
* Calculate type hash from TypeDescription (rep2011) (`#1027 <https://github.com/ros2/rcl/issues/1027>`_)
* Implement matched event (`#1033 <https://github.com/ros2/rcl/issues/1033>`_)
* use user-defined allocator to configure logging. (`#1047 <https://github.com/ros2/rcl/issues/1047>`_)
* user defined allocator should be used for rosout publisher. (`#1044 <https://github.com/ros2/rcl/issues/1044>`_)
* Add in inconsistent_topic implementation. (`#1024 <https://github.com/ros2/rcl/issues/1024>`_)
* doc update, ROS message accessibility depends on RMW implementation. (`#1043 <https://github.com/ros2/rcl/issues/1043>`_)
* Fix some warnings from clang. (`#1042 <https://github.com/ros2/rcl/issues/1042>`_)
* avoid unnecessary copy for rcutils_char_array_vsprintf. (`#1035 <https://github.com/ros2/rcl/issues/1035>`_)
* Contributors: Barry Xu, Chen Lihui, Chris Lalancette, Emerson Knapp, Geoffrey Biggs, Tomoya Fujita, methylDragon

5.9.0 (2023-03-01)
------------------
* Service introspection (`#997 <https://github.com/ros2/rcl/issues/997>`_)
* Cache disable flag to avoid reading environmental variable. (`#1029 <https://github.com/ros2/rcl/issues/1029>`_)
* Contributors: Brian, Tomoya Fujita

5.8.0 (2023-02-23)
------------------
* use parent logger (`#921 <https://github.com/ros2/rcl/issues/921>`_)
* Contributors: Chen Lihui

5.7.0 (2023-02-13)
------------------
* Add timer on reset callback (`#995 <https://github.com/ros2/rcl/issues/995>`_)
* Update rcl to C++17. (`#1031 <https://github.com/ros2/rcl/issues/1031>`_)
* Make sure to check the return value of rcl_clock_init in tests. (`#1030 <https://github.com/ros2/rcl/issues/1030>`_)
* Contributors: Chris Lalancette, mauropasse

5.6.0 (2022-12-05)
------------------
* Implement rcl_clock_time_started (`#1021 <https://github.com/ros2/rcl/issues/1021>`_)
* Make sure to reset errors more places in the tests. (`#1020 <https://github.com/ros2/rcl/issues/1020>`_)
  This makes it so we don't get as many warnings when the
  tests are running.
* [rolling] Update maintainers - 2022-11-07 (`#1017 <https://github.com/ros2/rcl/issues/1017>`_)
* Contributors: Audrow Nash, Chris Lalancette, methylDragon

5.5.0 (2022-11-02)
------------------
* Small cleanups to rcl (`#1013 <https://github.com/ros2/rcl/issues/1013>`_)
* use int64_t for period. (`#1010 <https://github.com/ros2/rcl/issues/1010>`_)
* Contributors: Chris Lalancette, Tomoya Fujita

5.4.1 (2022-09-13)
------------------
* fixed rcl_wait return error when timer cancelled (`#1003 <https://github.com/ros2/rcl/issues/1003>`_)
* remove duplicate packages in find_package and reorder (`#994 <https://github.com/ros2/rcl/issues/994>`_)
* Contributors: Chen Lihui, 정찬희

5.4.0 (2022-04-29)
------------------

5.3.1 (2022-04-26)
------------------
* Fix buffer overflow in argument parsing caused by lexer returning length beyond length of string (`#979 <https://github.com/ros2/rcl/issues/979>`_)
* Fix leak in test_subscription_content_filter_options.cpp (`#978 <https://github.com/ros2/rcl/issues/978>`_)
* Contributors: Shane Loretz

5.3.0 (2022-04-05)
------------------
* add content-filtered-topic interfaces (`#894 <https://github.com/ros2/rcl/issues/894>`_)
* Contributors: Chen Lihui

5.2.1 (2022-03-31)
------------------
* Add additional null check for timer argument (`#973 <https://github.com/ros2/rcl/issues/973>`_)
* Contributors: NoyZuberi

5.2.0 (2022-03-24)
------------------
* Allow forward slashes within a parameter name rule in argument parsing (`#860 <https://github.com/ros2/rcl/issues/860>`_)
* Suppress false positive from clang-tidy (`#951 <https://github.com/ros2/rcl/issues/951>`_)
* Fix missing terminating \0 in rcl_context_impl_t.argv (`#969 <https://github.com/ros2/rcl/issues/969>`_)
* test_publisher_wait_all_ack depends on rcpputils (`#968 <https://github.com/ros2/rcl/issues/968>`_)
* Micro-optimizations in rcl (`#965 <https://github.com/ros2/rcl/issues/965>`_)
* If timer canceled, rcl_timer_get_time_until_next_call returns TIMER_CANCELED (`#963 <https://github.com/ros2/rcl/issues/963>`_)
* Contributors: Chris Lalancette, Haowei Wen, Ivan Santiago Paunovic, Shane Loretz, William Woodall, mauropasse

5.1.0 (2022-03-01)
------------------
* Add Events Executor (`#839 <https://github.com/ros2/rcl/issues/839>`_)
* Remove fastrtps customization on test_events (`#960 <https://github.com/ros2/rcl/issues/960>`_)
* Add client/service QoS getters (`#941 <https://github.com/ros2/rcl/issues/941>`_)
* introduce ROS_DISABLE_LOAN_MSG to disable can_loan_messages. (`#949 <https://github.com/ros2/rcl/issues/949>`_)
* Install includes it include/${PROJECT_NAME} (`#959 <https://github.com/ros2/rcl/issues/959>`_)
* Contributors: Miguel Company, Shane Loretz, Tomoya Fujita, iRobot ROS, mauropasse

5.0.1 (2022-01-14)
------------------

5.0.0 (2021-12-14)
------------------
* Make rcl_difference_times args const (`#955 <https://github.com/ros2/rcl/issues/955>`_)
* Update inject_on_return test skipping logic (`#953 <https://github.com/ros2/rcl/issues/953>`_)
* Fix jump callbacks being called when zero time jump thresholds used (`#948 <https://github.com/ros2/rcl/issues/948>`_)
* Only change the default logger level if default_logger_level is set (`#943 <https://github.com/ros2/rcl/issues/943>`_)
* Add Library for wait_for_entity_helpers to deduplicate compilation (`#942 <https://github.com/ros2/rcl/issues/942>`_)
* Increase Windows timeout 15 -> 25 ms (`#940 <https://github.com/ros2/rcl/issues/940>`_)
* test should check specified number of entities. (`#935 <https://github.com/ros2/rcl/issues/935>`_)
* Contributors: Jafar Abdi, Scott K Logan, Shane Loretz, Tomoya Fujita

4.0.0 (2021-09-16)
------------------
* Fix up documentation build for rcl when using rosdoc2 (`#932 <https://github.com/ros2/rcl/issues/932>`_)
* Include rmw_event_t instead of forward declaring it (`#933 <https://github.com/ros2/rcl/issues/933>`_)
* Contributors: Michel Hidalgo

3.2.0 (2021-09-02)
------------------
* Add rcl_publisher_wait_for_all_acked support. (`#913 <https://github.com/ros2/rcl/issues/913>`_)
* Add tracing instrumentation for rcl_take. (`#930 <https://github.com/ros2/rcl/issues/930>`_)
* Fix #include in C++ typesupport example in rcl_subscription_init docblock. (`#927 <https://github.com/ros2/rcl/issues/927>`_)
* Update includes after rcutils/get_env.h deprecation. (`#917 <https://github.com/ros2/rcl/issues/917>`_)
* Use proper rcl_logging return value type and compare to constant. (`#916 <https://github.com/ros2/rcl/issues/916>`_)
* Contributors: Barry Xu, Christophe Bedard

3.1.2 (2021-04-26)
------------------
* Fix up test_network_flow_endpoints. (`#912 <https://github.com/ros2/rcl/issues/912>`_)
* Contributors: Chris Lalancette

3.1.1 (2021-04-12)
------------------
* Make test_two_timers_ready_before_timeout less flaky (`#911 <https://github.com/ros2/rcl/issues/911>`_)
* Add publishing instrumentation (`#905 <https://github.com/ros2/rcl/issues/905>`_)
* Contributors: Christophe Bedard, Ivan Santiago Paunovic

3.1.0 (2021-04-06)
------------------
* Unique network flows (`#880 <https://github.com/ros2/rcl/issues/880>`_)
* updating quality declaration links (re: `ros2/docs.ros2.org#52 <https://github.com/ros2/docs.ros2.org/issues/52>`_) (`#909 <https://github.com/ros2/rcl/issues/909>`_)
* Add functions for waiting for publishers and subscribers (`#907 <https://github.com/ros2/rcl/issues/907>`_)
* Revert "Mark cyclonedds test_service test as flakey (`#648 <https://github.com/ros2/rcl/issues/648>`_)" (`#904 <https://github.com/ros2/rcl/issues/904>`_)
* Guard against returning NULL or empty node names (`#570 <https://github.com/ros2/rcl/issues/570>`_)
* Contributors: Ananya Muddukrishna, Jacob Perron, Michel Hidalgo, shonigmann

3.0.1 (2021-03-25)
------------------
* Remove exceptions for rmw_connext_cpp tests. (`#903 <https://github.com/ros2/rcl/issues/903>`_)
* Contributors: Chris Lalancette

3.0.0 (2021-03-23)
------------------

2.6.0 (2021-03-18)
------------------
* Add support for rmw_connextdds (`#895 <https://github.com/ros2/rcl/issues/895>`_)
* Put an argument list of 'void' where no arguments are expected. (`#899 <https://github.com/ros2/rcl/issues/899>`_)
* Cleanup documentation for doxygen. (`#896 <https://github.com/ros2/rcl/issues/896>`_)
* Contributors: Andrea Sorbini, Chris Lalancette

2.5.2 (2021-02-05)
------------------
* Reference test resources directly from source tree (`#554 <https://github.com/ros2/rcl/issues/554>`_)
* Contributors: Scott K Logan

2.5.1 (2021-01-25)
------------------
* Re-add "Improve trigger test for graph guard condition (`#811 <https://github.com/ros2/rcl/issues/811>`_)" (`#884 <https://github.com/ros2/rcl/issues/884>`_)
* Revert "Improve trigger test for graph guard condition (`#811 <https://github.com/ros2/rcl/issues/811>`_)" (`#883 <https://github.com/ros2/rcl/issues/883>`_)
* Move the guard condition cleanup after removing callback. (`#877 <https://github.com/ros2/rcl/issues/877>`_)
* Make test_subscription_nominal_string_sequence more reliable (`#881 <https://github.com/ros2/rcl/issues/881>`_)
* Improve trigger test for graph guard condition (`#811 <https://github.com/ros2/rcl/issues/811>`_)
* Add NULL check in remap.c (`#879 <https://github.com/ros2/rcl/issues/879>`_)
* Contributors: Barry Xu, Chris Lalancette, Ivan Santiago Paunovic, Nikolai Morin

2.5.0 (2020-12-08)
------------------
* Add const to constant rcl_context functions (`#872 <https://github.com/ros2/rcl/issues/872>`_)
* Fix another failing test on CentOS 7 (`#863 <https://github.com/ros2/rcl/issues/863>`_)
* Update QDs to QL 1 (`#866 <https://github.com/ros2/rcl/issues/866>`_)
* Address clang static analysis issues (`#865 <https://github.com/ros2/rcl/issues/865>`_)
* Fix flaky test_info_by_topic (`#859 <https://github.com/ros2/rcl/issues/859>`_)
* Update QL (`#858 <https://github.com/ros2/rcl/issues/858>`_)
* Refactor for removing unnecessary source code (`#857 <https://github.com/ros2/rcl/issues/857>`_)
* Clarify storing of current_time (`#850 <https://github.com/ros2/rcl/issues/850>`_)
* Make tests in test_graph.cpp more reliable (`#854 <https://github.com/ros2/rcl/issues/854>`_)
* Fix for external log segfault after SIGINT (`#844 <https://github.com/ros2/rcl/issues/844>`_)
* Update tracetools QL and add to rcl_lifecycle's QD (`#845 <https://github.com/ros2/rcl/issues/845>`_)
* Make test logging rosout more reliable (`#846 <https://github.com/ros2/rcl/issues/846>`_)
* Return OK when finalizing zero-initialized contexts (`#842 <https://github.com/ros2/rcl/issues/842>`_)
* Zero initialize events an size_of_events members of rcl_wait_set_t (`#841 <https://github.com/ros2/rcl/issues/841>`_)
* Update deprecated gtest macros (`#818 <https://github.com/ros2/rcl/issues/818>`_)
* Contributors: Alejandro Hernández Cordero, Audrow Nash, Chen Lihui, Chris Lalancette, Christophe Bedard, Ivan Santiago Paunovic, Jacob Perron, Stephen Brawner, Thijs Raymakers, tomoya

2.4.0 (2020-10-19)
------------------
* Make sure to check the return value of rcl APIs. (`#838 <https://github.com/ros2/rcl/issues/838>`_)
* Add convenient node method to get a final topic/service name (`#835 <https://github.com/ros2/rcl/issues/835>`_)
* Contributors: Chris Lalancette, Ivan Santiago Paunovic

2.3.0 (2020-10-19)
------------------
* Remove redundant error formatting (`#834 <https://github.com/ros2/rcl/issues/834>`_)
* Fix memory leak in rcl_subscription_init()/rcl_publisher_init() (`#794 <https://github.com/ros2/rcl/issues/794>`_)
* Update maintainers (`#825 <https://github.com/ros2/rcl/issues/825>`_)
* Add a semicolon to RCUTILS_LOGGING_AUTOINIT. (`#816 <https://github.com/ros2/rcl/issues/816>`_)
* Improve error messages in rcl_lifecycle (`#742 <https://github.com/ros2/rcl/issues/742>`_)
* Fix memory leak on serialized message in test_publisher/subscription.cpp (`#801 <https://github.com/ros2/rcl/issues/801>`_)
* Fix memory leak because of mock test (`#800 <https://github.com/ros2/rcl/issues/800>`_)
* Spelling correction (`#798 <https://github.com/ros2/rcl/issues/798>`_)
* Fix that not to deallocate event impl in some failure case (`#790 <https://github.com/ros2/rcl/issues/790>`_)
* calling fini functions to avoid memory leak (`#791 <https://github.com/ros2/rcl/issues/791>`_)
* Contributors: Barry Xu, Chen Lihui, Chris Lalancette, Geoffrey Biggs, Ivan Santiago Paunovic, Jacob Perron, Lei Liu

2.2.0 (2020-09-02)
------------------
* Bump rcl arguments' API test coverage (`#777 <https://github.com/ros2/rcl/issues/777>`_)
* Fix rcl arguments' API memory leaks and bugs (`#778 <https://github.com/ros2/rcl/issues/778>`_)
* Add coverage tests wait module (`#769 <https://github.com/ros2/rcl/issues/769>`_)
* Fix wait set allocation cleanup (`#770 <https://github.com/ros2/rcl/issues/770>`_)
* Improve test coverage in rcl (`#764 <https://github.com/ros2/rcl/issues/764>`_)
* Check if rcutils_strdup() outcome immediately (`#768 <https://github.com/ros2/rcl/issues/768>`_)
* Cleanup rcl_get_secure_root() implementation (`#762 <https://github.com/ros2/rcl/issues/762>`_)
* Add fault injection macros to rcl functions (`#727 <https://github.com/ros2/rcl/issues/727>`_)
* Yield rcl_context_fini() error codes (`#763 <https://github.com/ros2/rcl/issues/763>`_)
* Do not invalidate context before successful shutdown (`#761 <https://github.com/ros2/rcl/issues/761>`_)
* Zero initialize guard condition on failed init (`#760 <https://github.com/ros2/rcl/issues/760>`_)
* Adding tests to arguments API (`#752 <https://github.com/ros2/rcl/issues/752>`_)
* Extend rcl_expand_topic_name() API test coverage (`#758 <https://github.com/ros2/rcl/issues/758>`_)
* Add coverage tests 94% to service API (`#756 <https://github.com/ros2/rcl/issues/756>`_)
* Clean up rcl_expand_topic_name() implementation (`#757 <https://github.com/ros2/rcl/issues/757>`_)
* Complete rcl enclave validation API coverage (`#751 <https://github.com/ros2/rcl/issues/751>`_)
* Cope with base function restrictions in mocks (`#753 <https://github.com/ros2/rcl/issues/753>`_)
* Fix allocation when copying arguments (`#748 <https://github.com/ros2/rcl/issues/748>`_)
* Complete rcl package's logging API test coverage (`#747 <https://github.com/ros2/rcl/issues/747>`_)
* Improve coverage to 95% in domain id, init option, rmw implementation id and log level modules (`#744 <https://github.com/ros2/rcl/issues/744>`_)
* Fix rcl package's logging API error code documentation and handling (`#746 <https://github.com/ros2/rcl/issues/746>`_)
* Fix bug error handling in get_param_files (`#743 <https://github.com/ros2/rcl/issues/743>`_)
* Complete subscription API test coverage (`#734 <https://github.com/ros2/rcl/issues/734>`_)
* increase timeouts in test_services fixtures for Connext (`#745 <https://github.com/ros2/rcl/issues/745>`_)
* Tweaks to client.c and subscription.c for cleaner init/fini (`#728 <https://github.com/ros2/rcl/issues/728>`_)
* Improve error checking and handling in subscription APIs (`#739 <https://github.com/ros2/rcl/issues/739>`_)
* Add deallocate calls to free strdup allocated memory (`#737 <https://github.com/ros2/rcl/issues/737>`_)
* Add missing calls to rcl_convert_rmw_ret_to_rcl_ret (`#738 <https://github.com/ros2/rcl/issues/738>`_)
* Add mock tests, publisher 95% coverage (`#732 <https://github.com/ros2/rcl/issues/732>`_)
* Restore env variables set in the test_failing_configuration. (`#733 <https://github.com/ros2/rcl/issues/733>`_)
* Expose qos setting for /rosout (`#722 <https://github.com/ros2/rcl/issues/722>`_)
* Reformat rmw_impl_id_check to call a testable function (`#725 <https://github.com/ros2/rcl/issues/725>`_)
* Add extra check for invalid event implementation (`#726 <https://github.com/ros2/rcl/issues/726>`_)
* Consolidate macro duplication (`#653 <https://github.com/ros2/rcl/issues/653>`_)
* Contributors: Ada-King, Dan Rose, Dirk Thomas, Jorge Perez, Michel Hidalgo, brawner, tomoya

2.1.0 (2020-07-22)
------------------
* Add test for subscription message lost event (`#705 <https://github.com/ros2/rcl/issues/705>`_)
* Add function rcl_event_is_valid (`#720 <https://github.com/ros2/rcl/issues/720>`_)
* Move actual domain id from node to context (`#718 <https://github.com/ros2/rcl/issues/718>`_)
* Removed doxygen warnings (`#712 <https://github.com/ros2/rcl/issues/712>`_)
* Remove some dead code.
* Make sure to call rcl_arguments_fini at the end of the test.
* Add remap needed null check (`#711 <https://github.com/ros2/rcl/issues/711>`_)
* Make public init/fini rosout publisher (`#704 <https://github.com/ros2/rcl/issues/704>`_)
* Move rcl_remap_copy to public header (`#709 <https://github.com/ros2/rcl/issues/709>`_)
* Contributors: Alejandro Hernández Cordero, Chris Lalancette, Ivan Santiago Paunovic, Jorge Perez

2.0.0 (2020-07-09)
------------------
* Implement a generic way to change logging levels (`#664 <https://github.com/ros2/rcl/issues/664>`_)
* Remove domain_id and localhost_only from node_options (`#708 <https://github.com/ros2/rcl/issues/708>`_)
* Add coverage tests (`#703 <https://github.com/ros2/rcl/issues/703>`_)
* Add bad arguments tests for coverage (`#698 <https://github.com/ros2/rcl/issues/698>`_)
* Remove unused internal prototypes (`#699 <https://github.com/ros2/rcl/issues/699>`_)
* Update quality declaration and coverage (`#674 <https://github.com/ros2/rcl/issues/674>`_)
* Add setter and getter for domain_id in rcl_init_options_t (`#678 <https://github.com/ros2/rcl/issues/678>`_)
* Remove unused pytest dependency from rcl. (`#695 <https://github.com/ros2/rcl/issues/695>`_)
* Fix link to latest API docs (`#692 <https://github.com/ros2/rcl/issues/692>`_)
* Keep domain id if ROS_DOMAIN_ID is invalid. (`#689 <https://github.com/ros2/rcl/issues/689>`_)
* Remove unused check context.c (`#691 <https://github.com/ros2/rcl/issues/691>`_)
* Add check rcl_node_options_copy invalid out (`#671 <https://github.com/ros2/rcl/issues/671>`_)
* Update tracetools' QL to 2 in rcl's QD (`#690 <https://github.com/ros2/rcl/issues/690>`_)
* Improve subscription coverage (`#681 <https://github.com/ros2/rcl/issues/681>`_)
* Improve rcl timer test coverage (`#680 <https://github.com/ros2/rcl/issues/680>`_)
* Improve wait sets test coverage (`#683 <https://github.com/ros2/rcl/issues/683>`_)
* Contributors: Alejandro Hernández Cordero, Chen Lihui, Chris Lalancette, Christophe Bedard, Ivan Santiago Paunovic, Jorge Perez, Michel Hidalgo, tomoya

1.2.0 (2020-06-18)
------------------
* Improve rcl init test coverage. (`#684 <https://github.com/ros2/rcl/issues/684>`_)
* Improve clock test coverage. (`#685 <https://github.com/ros2/rcl/issues/685>`_)
* Add message lost event (`#673 <https://github.com/ros2/rcl/issues/673>`_)
* Minor fixes to rcl clock implementation. (`#688 <https://github.com/ros2/rcl/issues/688>`_)
* Improve enclave validation test coverage. (`#682 <https://github.com/ros2/rcl/issues/682>`_)
* Use RCL_RET\_* codes only. (`#686 <https://github.com/ros2/rcl/issues/686>`_)
* Fixed doxygen warnings (`#677 <https://github.com/ros2/rcl/issues/677>`_)
* Add tests for rcl package (`#668 <https://github.com/ros2/rcl/issues/668>`_)
* Remove logging_external_interface.h, provided by rcl_logging_interface package now (`#676 <https://github.com/ros2/rcl/issues/676>`_)
* Print RCL_LOCALHOST_ENV_VAR if error happens via rcutils_get_env. (`#672 <https://github.com/ros2/rcl/issues/672>`_)
* Contributors: Alejandro Hernández Cordero, Chris Lalancette, Ivan Santiago Paunovic, Jorge Perez, Michel Hidalgo, tomoya

1.1.5 (2020-06-03)
------------------
* Fix conversions between rmw_localhost_only_t and bool (`#670 <https://github.com/ros2/rcl/issues/670>`_)
* Contributors: Jorge Perez

1.1.4 (2020-06-02)
------------------
* Ensure rcl_publisher_init() fails safely (`#667 <https://github.com/ros2/rcl/issues/667>`_)
* Contributors: Michel Hidalgo

1.1.3 (2020-06-01)
------------------
* Add Security Vulnerability Policy pointing to REP-2006 (`#661 <https://github.com/ros2/rcl/issues/661>`_)
* Add tests to publisher and init modules of rcl (`#657 <https://github.com/ros2/rcl/issues/657>`_)
* Contributors: Chris Lalancette, Jorge Perez

1.1.2 (2020-05-28)
------------------
* Improve docblocks (`#659 <https://github.com/ros2/rcl/issues/659>`_)
* Contributors: Alejandro Hernández Cordero

1.1.1 (2020-05-26)
------------------

1.1.0 (2020-05-22)
------------------
* Expose rcl default logging output handler (`#660 <https://github.com/ros2/rcl/issues/660>`_)
* Remove deprecated functions (`#658 <https://github.com/ros2/rcl/issues/658>`_)
* Warn about unused return value for set_logger_level (`#652 <https://github.com/ros2/rcl/issues/652>`_)
* Mark cyclonedds test_service test as flakey (`#648 <https://github.com/ros2/rcl/issues/648>`_)
* Convert sleep_for into appropriate logic in tests(`#631 <https://github.com/ros2/rcl/issues/631>`_)
* Reduce timeouts in tests(`#613 <https://github.com/ros2/rcl/issues/613>`_)
* Add tests for time.c and timer.c (`#599 <https://github.com/ros2/rcl/issues/599>`_)
* Update Quality Declaration for 1.0 (`#647 <https://github.com/ros2/rcl/issues/647>`_)
* Contributors: Barry Xu, Dirk Thomas, Ivan Santiago Paunovic, Jorge Perez, Tully Foote, brawner

1.0.0 (2020-05-12)
------------------
* Remove MANUAL_BY_NODE liveliness API (`#645 <https://github.com/ros2/rcl/issues/645>`_)
* Make test_two_timers* more reliable (`#640 <https://github.com/ros2/rcl/issues/640>`_)
* Contributors: Ivan Santiago Paunovic

0.9.1 (2020-05-08)
------------------
* Included features (`#644 <https://github.com/ros2/rcl/issues/644>`_)
* Current state Quality Declaration (`#639 <https://github.com/ros2/rcl/issues/639>`_)
* Initialize service timestamps to 0 and test. (`#642 <https://github.com/ros2/rcl/issues/642>`_)
* Contributors: Alejandro Hernández Cordero, Ingo Lütkebohle, Jorge Perez

0.9.0 (2020-04-29)
------------------
* Fix std::string construction in test (`#636 <https://github.com/ros2/rcl/issues/636>`_)
* Add basic functionality tests for validate_enclave_name and subscription (`#624 <https://github.com/ros2/rcl/issues/624>`_)
* Save allocator for RCL_CLOCK_UNINITIALIZED clock (`#623 <https://github.com/ros2/rcl/issues/623>`_)
* Implement service info structure with timestamps (`#627 <https://github.com/ros2/rcl/issues/627>`_)
* Add support for taking a sequence of messages (`#614 <https://github.com/ros2/rcl/issues/614>`_)
* Message info with timestamps support in rcl (`#619 <https://github.com/ros2/rcl/issues/619>`_)
* Don't call ``rcl_logging_configure/rcl_logging_fini`` in ``rcl_init/rcl_shutdown`` (`#579 <https://github.com/ros2/rcl/issues/579>`_)
* Export targets in a addition to include directories / libraries (`#629 <https://github.com/ros2/rcl/issues/629>`_)
* Document rcl_pub/etc_fini() must come before rcl_node_fini() (`#625 <https://github.com/ros2/rcl/issues/625>`_)
* Update security environment variables (`#617 <https://github.com/ros2/rcl/issues/617>`_)
* Add visibility to rcl_timer_get_allocator (`#610 <https://github.com/ros2/rcl/issues/610>`_)
* Fix test_publisher memory leaks reported by asan (`#567 <https://github.com/ros2/rcl/issues/567>`_)
* security-context -> enclave (`#612 <https://github.com/ros2/rcl/issues/612>`_)
* Rename rosidl_generator_c namespace to rosidl_runtime_c (`#616 <https://github.com/ros2/rcl/issues/616>`_)
* Rename rosidl_generator_cpp namespace to rosidl_runtime_cpp (`#615 <https://github.com/ros2/rcl/issues/615>`_)
* Fix security directory lookup for '/' security contexts (`#609 <https://github.com/ros2/rcl/issues/609>`_)
* Changed rosidl_generator_c/cpp to rosidl_runtime_c/cpp (`#588 <https://github.com/ros2/rcl/issues/588>`_)
* Remove deprecated CLI rules (`#603 <https://github.com/ros2/rcl/issues/603>`_)
* Use keystore root as security root directory, and not contexts folder (`#607 <https://github.com/ros2/rcl/issues/607>`_)
* Remove tinydir_vendor dependency (`#608 <https://github.com/ros2/rcl/issues/608>`_)
* Add missing allocator check for NULL (`#606 <https://github.com/ros2/rcl/issues/606>`_)
* Change naming style for private functions (`#597 <https://github.com/ros2/rcl/issues/597>`_)
* Switch to one Participant per Context (`#515 <https://github.com/ros2/rcl/issues/515>`_)
* Support for ON_REQUESTED_INCOMPATIBLE_QOS and ON_OFFERED_INCOMPATIBLE_QOS events (`#535 <https://github.com/ros2/rcl/issues/535>`_)
* Small typo fix (`#604 <https://github.com/ros2/rcl/issues/604>`_)
* Update docstring with new possible return code (`#600 <https://github.com/ros2/rcl/issues/600>`_)
* Add missing node destruction (`#601 <https://github.com/ros2/rcl/issues/601>`_)
* Test that nodes are returned with correct multiplicity (`#598 <https://github.com/ros2/rcl/issues/598>`_)
* Trigger guard condition when timer is reset (`#589 <https://github.com/ros2/rcl/issues/589>`_)
* Clock API improvements (`#580 <https://github.com/ros2/rcl/issues/580>`_)
* Fix memory leak in rcl_arguments (`#564 <https://github.com/ros2/rcl/issues/564>`_)
* Don't check history depth if RMW_QOS_POLICY_HISTORY_KEEP_ALL (`#593 <https://github.com/ros2/rcl/issues/593>`_)
* Fix alloc-dealloc-mismatch(new->free) in test_info_by_topic (`#469 <https://github.com/ros2/rcl/issues/469>`_) (`#569 <https://github.com/ros2/rcl/issues/569>`_)
* Use 10sec lifespan in rosout publisher qos (`#587 <https://github.com/ros2/rcl/issues/587>`_)
* Document clock types (`#578 <https://github.com/ros2/rcl/issues/578>`_)
* Make rosout publisher transient local with a depth of 1000 (`#582 <https://github.com/ros2/rcl/issues/582>`_)
* Enable TestInfoByTopicFixture unit tests for other rmw_implementations (`#583 <https://github.com/ros2/rcl/issues/583>`_)
* Fix memory leak in test_subscription_nominal (`#469 <https://github.com/ros2/rcl/issues/469>`_) (`#562 <https://github.com/ros2/rcl/issues/562>`_)
* Update rmw_topic_endpoint_info_array usage (`#576 <https://github.com/ros2/rcl/issues/576>`_)
* Add rcl versions of rmw_topic_endpoint_info* types (`#558 <https://github.com/ros2/rcl/issues/558>`_)
* Enable test for rcl_get_subscriptions_info_by_topic / rcl_get_publishers_info_by_topic for Cyclone (`#572 <https://github.com/ros2/rcl/issues/572>`_)
* Fixed missing initialization and fixed qos checking in test (`#571 <https://github.com/ros2/rcl/issues/571>`_)
* Fix test_count_matched memory leaks reported by asan `#567 <https://github.com/ros2/rcl/issues/567>`_ (`#568 <https://github.com/ros2/rcl/issues/568>`_)
* Code style only: wrap after open parenthesis if not in one line (`#565 <https://github.com/ros2/rcl/issues/565>`_)
* Fix return type of rcl_publisher_get_subscription_count() (`#559 <https://github.com/ros2/rcl/issues/559>`_)
* Fix doc strings (`#557 <https://github.com/ros2/rcl/issues/557>`_)
* Implement functions to get publisher and subcription informations like QoS policies from topic name (`#511 <https://github.com/ros2/rcl/issues/511>`_)
* Use absolute topic name for ``rosout`` (`#549 <https://github.com/ros2/rcl/issues/549>`_)
* Set allocator before goto fail (`#546 <https://github.com/ros2/rcl/issues/546>`_)
* Add public facing API for validating rcl_wait_set_t (`#538 <https://github.com/ros2/rcl/issues/538>`_)
* Add flag to enable/disable rosout logging in each node individually. (`#532 <https://github.com/ros2/rcl/issues/532>`_)
* Treat __name the same as __node (`#494 <https://github.com/ros2/rcl/issues/494>`_)
* Contributors: Alejandro Hernández Cordero, Barry Xu, Chris Lalancette, Dan Rose, Dennis Potman, Dirk Thomas, DongheeYe, Ingo Lütkebohle, Ivan Santiago Paunovic, Jacob Perron, Jaison Titus, Jorge Perez, Miaofei Mei, Michael Carroll, Michel Hidalgo, Mikael Arguedas, P. J. Reed, Ruffin, Shane Loretz, William Woodall, y-okumura-isp

0.8.3 (2019-11-08)
------------------
* Support CLI parameter overrides using dots instead of slashes. (`#530 <https://github.com/ros2/rcl/issues/530>`_)
  Signed-off-by: Michel Hidalgo <michel@ekumenlabs.com>
* Contributors: Michel Hidalgo

0.8.2 (2019-10-23)
------------------
* Remove the prototype from rcl_impl_getenv. (`#525 <https://github.com/ros2/rcl/issues/525>`_)
* Use return_loaned_message_from (`#523 <https://github.com/ros2/rcl/issues/523>`_)
* Avoid ready_fn and self.proc_info (`#522 <https://github.com/ros2/rcl/issues/522>`_)
* Add localhost option to node creation (`#520 <https://github.com/ros2/rcl/issues/520>`_)
* Add initial instrumentation (`#473 <https://github.com/ros2/rcl/issues/473>`_)
* Zero copy api (`#506 <https://github.com/ros2/rcl/issues/506>`_)
* Don't create rosout publisher instance unless required. (`#514 <https://github.com/ros2/rcl/issues/514>`_)
* Handle zero non-ROS specific args properly in rcl_remove_ros_arguments (`#518 <https://github.com/ros2/rcl/issues/518>`_)
* Update rcl_node_init docstring (`#517 <https://github.com/ros2/rcl/issues/517>`_)
* Remove vestigial references to rcl_ok() (`#516 <https://github.com/ros2/rcl/issues/516>`_)
* Add mechanism to pass rmw impl specific payloads during pub/sub creation (`#513 <https://github.com/ros2/rcl/issues/513>`_)
* Contributors: Brian Marchi, Chris Lalancette, Ingo Lütkebohle, Jacob Perron, Karsten Knese, Michel Hidalgo, Peter Baughman, William Woodall, tomoya

0.8.1 (2019-10-08)
------------------
* Switch the default logging implementation to spdlog.
* Contributors: Chris Lalancette

0.8.0 (2019-09-26)
------------------
* Delete rcl_impl_getenv, replaced by rcutils_get_env (`#502 <https://github.com/ros2/rcl/issues/502>`_)
* Parse CLI parameters and YAML files (`#508 <https://github.com/ros2/rcl/issues/508>`_)
* Add specific return code for non existent node (`#492 <https://github.com/ros2/rcl/issues/492>`_)
* Add node name and namespace validation to graph functions (`#499 <https://github.com/ros2/rcl/issues/499>`_)
* Bring back deprecated CLI arguments (`#496 <https://github.com/ros2/rcl/issues/496>`_)
* Polish rcl arguments implementation (`#497 <https://github.com/ros2/rcl/issues/497>`_)
* Uncoment some test_graph test cases after fix in rmw_fastrtps (`ros2/rmw_fastrtps#316 <https://github.com/ros2/rmw_fastrtps/issues/316>`_) (`#498 <https://github.com/ros2/rcl/issues/498>`_)
* Promote special CLI rules to flags (`#495 <https://github.com/ros2/rcl/issues/495>`_)
* Fail fast on invalid ROS arguments (`#493 <https://github.com/ros2/rcl/issues/493>`_)
* Enforce -r/--remap flags. (`#491 <https://github.com/ros2/rcl/issues/491>`_)
* Support parameter overrides and remap rules flags on command line (`#483 <https://github.com/ros2/rcl/issues/483>`_)
* Allow get_node_names to return result in any order (`#488 <https://github.com/ros2/rcl/issues/488>`_)
* rosout init and fini marked as RCL_PUBLIC (`#479 <https://github.com/ros2/rcl/issues/479>`_)
* included header in logging_rosout.c (`#478 <https://github.com/ros2/rcl/issues/478>`_)
* Migrate to '--ros-args ... [--]'-based ROS args extraction (`#477 <https://github.com/ros2/rcl/issues/477>`_)
* Improve security error messages  (`#480 <https://github.com/ros2/rcl/issues/480>`_)
* Add function for getting clients by node (`#459 <https://github.com/ros2/rcl/issues/459>`_)
* Remove special case check for manual_by_node for rmw_fastrtps (`#467 <https://github.com/ros2/rcl/issues/467>`_)
* Fix memory leak of 56 bytes in test_graph
* Change tests to try MANUAL_BY_TOPIC liveliness for FastRTPS (`#465 <https://github.com/ros2/rcl/issues/465>`_)
* Implement get_actual_qos() for subscriptions (`#455 <https://github.com/ros2/rcl/issues/455>`_)
* Log warning when remapping to an invalid node name (`#454 <https://github.com/ros2/rcl/issues/454>`_)
* Use size_t printf format for size_t variable (`#453 <https://github.com/ros2/rcl/issues/453>`_)
* Contributors: Alberto Soragna, Emerson Knapp, Jacob Perron, M. M, Michel Hidalgo, Mikael Arguedas, Víctor Mayoral Vilches, eboasson, ivanpauno

0.7.4 (2019-05-29)
------------------
* Fix tests now that FastRTPS correctly reports that liveliness is not supported (`#452 <https://github.com/ros2/rcl/issues/452>`_)
* In test_events, wait for discovery to be complete bidirectionally before moving on (`#451 <https://github.com/ros2/rcl/issues/451>`_)
* fix leak in test_service (`#447 <https://github.com/ros2/rcl/issues/447>`_)
* fix leak in test_guard_condition (`#446 <https://github.com/ros2/rcl/issues/446>`_)
* fix leak in test_get_actual_qos (`#445 <https://github.com/ros2/rcl/issues/445>`_)
* fix leak in test_expand_topic_name (`#444 <https://github.com/ros2/rcl/issues/444>`_)
* Contributors: Abby Xu, Emerson Knapp

0.7.3 (2019-05-20)
------------------
* Fixed memory leak in ``test_client`` (`#443 <https://github.com/ros2/rcl/issues/443>`_)
* Fixed memory leaks in ``test_wait.cpp`` (`#439 <https://github.com/ros2/rcl/issues/439>`_)
* Fixed memory leak in ``test_context`` (`#441 <https://github.com/ros2/rcl/issues/441>`_)
* Fixed memory leak in ``test_init`` (`#440 <https://github.com/ros2/rcl/issues/440>`_)
* Enabled rcl ``test_events`` unit tests on macOS (`#433 <https://github.com/ros2/rcl/issues/433>`_)
* Enabled deadline tests for FastRTPS (`#438 <https://github.com/ros2/rcl/issues/438>`_)
* Corrected use of ``launch_testing.assert.assertExitCodes`` (`#437 <https://github.com/ros2/rcl/issues/437>`_)
* Reverted "Changes the default 3rd party logger from rcl_logging_noop to… (`#436 <https://github.com/ros2/rcl/issues/436>`_)
* Fixed memory leaks in ``test_security_directory`` (`#420 <https://github.com/ros2/rcl/issues/420>`_)
* Fixed a memory leak in rcl context fini (`#434 <https://github.com/ros2/rcl/issues/434>`_)
* Contributors: Abby Xu, Cameron Evans, Chris Lalancette, Dirk Thomas, M. M, ivanpauno

0.7.2 (2019-05-08)
------------------
* Changes the default 3rd party logger from rcl_logging_noop to rcl_logging_log4cxx (`#425 <https://github.com/ros2/rcl/issues/425>`_)
* fix leak in node.c (`#424 <https://github.com/ros2/rcl/issues/424>`_)
* Add new RCL_RET_UNSUPPORTED (`#432 <https://github.com/ros2/rcl/issues/432>`_)
* New interfaces and their implementations for QoS features (`#408 <https://github.com/ros2/rcl/issues/408>`_)
* Add an allocator to the external logging initialization. (`#430 <https://github.com/ros2/rcl/issues/430>`_)
* fix buffer overflow in test_security_dir (`#423 <https://github.com/ros2/rcl/issues/423>`_)
* Rmw preallocate (`#428 <https://github.com/ros2/rcl/issues/428>`_)
* Use new test interface definitions (`#427 <https://github.com/ros2/rcl/pull/427>`_)
* Migrate launch tests to new launch_testing features & API (`#405 <https://github.com/ros2/rcl/issues/405>`_)
* Fix argument passed to logging macros (`#421 <https://github.com/ros2/rcl/issues/421>`_)
* Make sure to initialize the bool field. (`#426 <https://github.com/ros2/rcl/issues/426>`_)
* Contributors: Abby Xu, Chris Lalancette, Emerson Knapp, Jacob Perron, M. M, Michael Carroll, Michel Hidalgo, Nick Burek, Thomas Moulard

0.7.1 (2019-04-29)
------------------
* Replaced reinterperet_cast with static_cast. (`#410 <https://github.com/ros2/rcl/issues/410>`_)
* Fixed leak in __wait_set_clean_up. (`#418 <https://github.com/ros2/rcl/issues/418>`_)
* Updated initialization of rmw_qos_profile_t struct instances. (`#416 <https://github.com/ros2/rcl/issues/416>`_)
* Contributors: Dirk Thomas, M. M, jhdcs

0.7.0 (2019-04-14)
------------------
* Added more test cases for graph API + fix bug. (`#404 <https://github.com/ros2/rcl/issues/404>`_)
* Fixed missing include. (`#413 <https://github.com/ros2/rcl/issues/413>`_)
* Updated to use pedantic. (`#412 <https://github.com/ros2/rcl/issues/412>`_)
* Added function to get publisher actual qos settings. (`#406 <https://github.com/ros2/rcl/issues/406>`_)
* Refactored graph API docs. (`#401 <https://github.com/ros2/rcl/issues/401>`_)
* Updated to use ament_target_dependencies where possible. (`#400 <https://github.com/ros2/rcl/issues/400>`_)
* Fixed regression around fully qualified node name. (`#402 <https://github.com/ros2/rcl/issues/402>`_)
* Added function rcl_names_and_types_init. (`#403 <https://github.com/ros2/rcl/issues/403>`_)
* Fixed uninitialize sequence number of client. (`#395 <https://github.com/ros2/rcl/issues/395>`_)
* Added launch along with launch_testing as test dependencies. (`#393 <https://github.com/ros2/rcl/issues/393>`_)
* Set symbol visibility to hidden for rcl. (`#391 <https://github.com/ros2/rcl/issues/391>`_)
* Updated to split test_token to avoid compiler note. (`#392 <https://github.com/ros2/rcl/issues/392>`_)
* Dropped legacy launch API usage. (`#387 <https://github.com/ros2/rcl/issues/387>`_)
* Improved security directory lookup. (`#332 <https://github.com/ros2/rcl/issues/332>`_)
* Enforce non-null argv values on rcl_init(). (`#388 <https://github.com/ros2/rcl/issues/388>`_)
* Removed incorrect argument documentation. (`#361 <https://github.com/ros2/rcl/issues/361>`_)
* Changed error to warning for multiple loggers. (`#384 <https://github.com/ros2/rcl/issues/384>`_)
* Added rcl_node_get_fully_qualified_name. (`#255 <https://github.com/ros2/rcl/issues/255>`_)
* Updated rcl_remap_t to use the PIMPL pattern. (`#377 <https://github.com/ros2/rcl/issues/377>`_)
* Fixed documentation typo. (`#376 <https://github.com/ros2/rcl/issues/376>`_)
* Removed test circumvention now that a bug is fixed in rmw_opensplice. (`#368 <https://github.com/ros2/rcl/issues/368>`_)
* Updated to pass context to wait set, and fini rmw context. (`#373 <https://github.com/ros2/rcl/issues/373>`_)
* Updated to publish logs to Rosout. (`#350 <https://github.com/ros2/rcl/issues/350>`_)
* Contributors: AAlon, Dirk Thomas, Jacob Perron, M. M, Michael Carroll, Michel Hidalgo, Mikael Arguedas, Nick Burek, RARvolt, Ross Desmond, Sachin Suresh Bhat, Shane Loretz, William Woodall, ivanpauno

0.6.4 (2019-01-11)
------------------
* Added method for accessing rmw_context from rcl_context (`#372 <https://github.com/ros2/rcl/issues/372>`_)
* Added guard against bad allocation when calling rcl_arguments_copy() (`#367 <https://github.com/ros2/rcl/issues/367>`_)
* Updated to ensure that context instance id storage is aligned correctly (`#365 <https://github.com/ros2/rcl/issues/365>`_)
* Fixed error from uncrustify v0.68 (`#364 <https://github.com/ros2/rcl/issues/364>`_)
* Contributors: Jacob Perron, William Woodall, sgvandijk

0.6.3 (2018-12-13)
------------------
* Set rmw_wait timeout using ros timers too (`#357 <https://github.com/ros2/rcl/issues/357>`_)
* Contributors: Shane Loretz

0.6.2 (2018-12-13)
------------------
* Updated docs about possibility of rcl_take not taking (`#356 <https://github.com/ros2/rcl/issues/356>`_)
* Bugfix: ensure NULL timeout is passed to rmw_wait() when min_timeout is not set
  Otherwise, there is a risk of integer overflow (e.g. in rmw_fastrtps) and rmw_wait() will wake immediately.
* Contributors: Jacob Perron, William Woodall

0.6.1 (2018-12-07)
------------------
* Added new cli parameters for configuring the logging. (`#327 <https://github.com/ros2/rcl/issues/327>`_)
* Added node graph api to rcl. (`#333 <https://github.com/ros2/rcl/issues/333>`_)
* Fixed compiler warning in clang (`#345 <https://github.com/ros2/rcl/issues/345>`_)
* Refactored init to not be global (`#336 <https://github.com/ros2/rcl/issues/336>`_)
* Methods to retrieve matched counts on pub/sub. (`#326 <https://github.com/ros2/rcl/issues/326>`_)
* Updated to output index in container when adding an entity to a wait set. (`#335 <https://github.com/ros2/rcl/issues/335>`_)
* Contributors: Jacob Perron, Michael Carroll, Nick Burek, Ross Desmond, William Woodall

0.6.0 (2018-11-16)
------------------
* Updated to expand node_secure_root using local_namespace (`#300 <https://github.com/ros2/rcl/issues/300>`_)
* Moved stdatomic helper to rcutils (`#324 <https://github.com/ros2/rcl/issues/324>`_)
* Added subfolder argument to the ROSIDL_GET_SRV_TYPE_SUPPORT macro (`#322 <https://github.com/ros2/rcl/issues/322>`_)
* Updated to use new error handling API from rcutils (`#314 <https://github.com/ros2/rcl/issues/314>`_)
* Fixed minor documentation issues (`#305 <https://github.com/ros2/rcl/issues/305>`_)
* Added macro semicolons (`#303 <https://github.com/ros2/rcl/issues/303>`_)
* Added Rcl timer with ros time (`#286 <https://github.com/ros2/rcl/issues/286>`_)
* Updated to ensure that timer period is non-negative (`#295 <https://github.com/ros2/rcl/issues/295>`_)
* Fixed calculation of next timer call (`#291 <https://github.com/ros2/rcl/issues/291>`_)
* Updated to null deallocated jump callbacks (`#294 <https://github.com/ros2/rcl/issues/294>`_)
* Included namespaces in get_node_names. (`#287 <https://github.com/ros2/rcl/issues/287>`_)
* Fixed documentation issues (`#288 <https://github.com/ros2/rcl/issues/288>`_)
* Updated to check if pointers are null before calling memset (`#290 <https://github.com/ros2/rcl/issues/290>`_)
* Added multiple time jump callbacks to clock (`#284 <https://github.com/ros2/rcl/issues/284>`_)
* Consolidated wait set functions (`#285 <https://github.com/ros2/rcl/issues/285>`_)
  * Consolidate functions to clear wait set
  Added rcl_wait_set_clear()
  Added rcl_wait_set_resize()
  Removed
  rcl_wait_set_clear_subscriptions()
  rcl_wait_set_clear_guard_conditions()
  rcl_wait_set_clear_clients()
  rcl_wait_set_clear_services()
  rcl_wait_set_clear_timers()
  rcl_wait_set_resize_subscriptions()
  rcl_wait_set_resize_guard_conditions()
  rcl_wait_set_resize_timers()
  rcl_wait_set_resize_clients()
  rcl_wait_set_resize_services()
* ROS clock storage initially set to zero (`#283 <https://github.com/ros2/rcl/issues/283>`_)
* Fixed issue with deallocation of parameter_files (`#279 <https://github.com/ros2/rcl/issues/279>`_)
* Update to initialize memory before sending a message (`#277 <https://github.com/ros2/rcl/issues/277>`_)
* Set error message when clock type is not ROS_TIME (`#275 <https://github.com/ros2/rcl/issues/275>`_)
* Copy allocator passed in to clock init (`#274 <https://github.com/ros2/rcl/issues/274>`_)
* Update to initialize timer with clock (`#272 <https://github.com/ros2/rcl/issues/272>`_)
* Updated to use test_msgs instead of std_msgs in tests (`#270 <https://github.com/ros2/rcl/issues/270>`_)
* Added regression test for node:__ns remapping (`#263 <https://github.com/ros2/rcl/issues/263>`_)
* Updated to support Uncrustify 0.67 (`#266 <https://github.com/ros2/rcl/issues/266>`_)
* Contributors: Chris Lalancette, Chris Ye, Dirk Thomas, Jacob Perron, Michael Carroll, Mikael Arguedas, Ruffin, Shane Loretz, William Woodall, dhood

0.5.0 (2018-06-25)
------------------
* Updated code to only use ``rcutils_allocator_t`` and not use system memory functions directly. (`#261 <https://github.com/ros2/rcl/issues/261>`_)
* Changed code to use ``rcutils_format_string()`` rather than ``malloc`` and ``rcutils_snprintf()`` (`#240 <https://github.com/ros2/rcl/issues/240>`_)
* Added functions for dealing with serialized messages. (`#170 <https://github.com/ros2/rcl/issues/170>`_)
* Updated to use ``test_msgs`` instead of ``example_interfaces``. (`#259 <https://github.com/ros2/rcl/issues/259>`_)
* Added regression test for the Connext specific 'wrong type writer' error. (`#257 <https://github.com/ros2/rcl/issues/257>`_)
* Added the ability to set the default logger level from command line. (`#256 <https://github.com/ros2/rcl/issues/256>`_)
* Refactored the ``memory_tools`` testing API to ``osrf_testing_tools_cpp`` (`#238 <https://github.com/ros2/rcl/issues/238>`_)
* Added support for passing YAML parameter files via the command line arguments.  (`#253 <https://github.com/ros2/rcl/issues/253>`_)
* Migrated existing uses of ``launch`` to use the same API in it's new API ``launch.legacy``. (`#250 <https://github.com/ros2/rcl/issues/250>`_)
* Added a printed warning if non-FQN namespace remapping is passed. (`#248 <https://github.com/ros2/rcl/issues/248>`_)
* Made some changes toward MISRA C compliance. (`#229 <https://github.com/ros2/rcl/issues/229>`_)
* Changed ``rcl_node_init()`` so that it now copies node options passed into it (`#231 <https://github.com/ros2/rcl/issues/231>`_)
* Fixed some memory leaks in ``test_arguments`` (`#230 <https://github.com/ros2/rcl/issues/230>`_)
* Extended static remapping feature with support for the url scheme (`#227 <https://github.com/ros2/rcl/issues/227>`_)
* Made a change to force ``rcl_arguments_t`` to be zero initialized. (`#225 <https://github.com/ros2/rcl/issues/225>`_)
* Updated documentation for ``rmw_get_node_names()`` to mention the potential for null values (`#214 <https://github.com/ros2/rcl/issues/214>`_)
* Fix an issue with signed time difference. (`#224 <https://github.com/ros2/rcl/issues/224>`_)
* Changed library export order to fix static linking (`#216 <https://github.com/ros2/rcl/issues/216>`_)
* Implemented static remapping over command line arguments (`#217 <https://github.com/ros2/rcl/issues/217>`_ and `#221 <https://github.com/ros2/rcl/issues/221>`_)
* Added a sized validation function for the topic name as ``rcl_validate_topic_name_with_size()`` (`#220 <https://github.com/ros2/rcl/issues/220>`_)
* Added a logger name and stored it in the rcl node structure (`#212 <https://github.com/ros2/rcl/issues/212>`_)
* Changed ``rcutils_time_point_value_t`` type from ``uint64_t`` to ``int64_t`` (`#208 <https://github.com/ros2/rcl/issues/208>`_)
* Fixed a potential bug by resetting the ``RMWCount`` when using the ``DEALLOC`` macro on rmw storage of a wait set (`#209 <https://github.com/ros2/rcl/issues/209>`_ and `#211 <https://github.com/ros2/rcl/issues/211>`_)
  * Signed-off-by: jwang <jing.j.wang@intel.com>
* Fixed a potential bug by resetting ``wait_set`` type index in the ``SET_RESIZE`` macro (`#207 <https://github.com/ros2/rcl/issues/207>`_)
  * Signed-off-by: jwang <jing.j.wang@intel.com>
* Removed a slash behind ``SET_CLEAR`` MACRO (`#206 <https://github.com/ros2/rcl/issues/206>`_)
  * Signed-off-by: jwang <jing.j.wang@intel.com>
* Changed rmw result validation string to not ever return nullptr (`#193 <https://github.com/ros2/rcl/issues/193>`_)
  * Signed-off-by: Ethan Gao <ethan.gao@linux.intel.com>
* Clarified that ``rcl_take_response()`` populates the ``request_header`` (`#205 <https://github.com/ros2/rcl/issues/205>`_)
* Removed a now obsolete connext workaround (`#203 <https://github.com/ros2/rcl/issues/203>`_)
* Fixed a potential segmentation fault due to a nullptr dereference (`#202 <https://github.com/ros2/rcl/issues/202>`_)
  * Signed-off-by: Ethan Gao <ethan.gao@linux.intel.com>
* Contributors: Dirk Thomas, Ethan Gao, Karsten Knese, Michael Carroll, Mikael Arguedas, Shane Loretz, William Woodall, dhood, jwang11, serge-nikulin
