# 도구 레퍼런스 (자동 생성)

**이 파일은 손으로 고치지 마세요.** `python Python/scripts/gen_tool_docs.py`로 다시 만듭니다.

생성일 2026-12-28 · 등록된 도구 **59개** · 플러그인이 받는 커맨드 **65개**

Docs/Tools/ 아래의 나머지 md 문서는 포크 시점(2026-07)에 멈춰 있습니다. 실제로 부를 수 있는 것이 무엇인지는 이 파일이 기준입니다.

## blueprint_tools.py (14개)

| 도구 | 인자 | 설명 |
|---|---|---|
| `add_component_to_blueprint` | `blueprint_name, component_type, component_name, location, rotation, scale, component_properties` | Add a component to a Blueprint. |
| `add_data_table_row` | `data_table_path, row_name, row_data` | Create a new row in a DataTable asset. |
| `add_struct_variable` | `struct_path, field_name, field_type, container_type, map_value_type, default_value` | Append one field to an existing User Defined Struct. |
| `compile_blueprint` | `blueprint_name` | Compile a Blueprint. |
| `create_blueprint` | `name, parent_class` | Create a new Blueprint class. |
| `create_user_defined_struct` | `name, path, fields` | Create a User Defined Struct asset with the given fields. |
| `get_data_table_row` | `data_table_path, row_name` | Read a single row's current field values from a DataTable asset. |
| `remove_data_table_row` | `data_table_path, row_name` | Delete a row from a DataTable asset. |
| `rename_data_table_row` | `data_table_path, old_row_name, new_row_name` | Change a DataTable row's Row Name, keeping its field values. |
| `set_blueprint_property` | `blueprint_name, property_name, property_value` | Set a property on a Blueprint class default object. |
| `set_component_property` | `blueprint_name, component_name, property_name, property_value` | Set a property on a component in a Blueprint. |
| `set_data_table_row` | `data_table_path, row_name, row_data` | Patch fields on an existing DataTable row (does not create new rows). |
| `set_physics_properties` | `blueprint_name, component_name, simulate_physics, gravity_enabled, mass, linear_damping, angular_damping` | Set physics properties on a component. |
| `set_static_mesh_properties` | `blueprint_name, component_name, static_mesh` | Set static mesh properties on a StaticMeshComponent. |

## editor_tools.py (8개)

| 도구 | 인자 | 설명 |
|---|---|---|
| `delete_actor` | `name` | Delete an actor by name. |
| `find_actors_by_name` | `pattern` | Find actors in the current level whose name matches a pattern. |
| `get_actor_properties` | `name` | Get an actor's transform and all of its editable/blueprint-visible properties. |
| `get_actors_in_level` | — | Get a list of all actors in the current level. |
| `set_actor_property` | `name, property_name, property_value` | Set a property on an actor. |
| `set_actor_transform` | `name, location, rotation, scale` | Set the transform of an actor. |
| `spawn_actor` | `name, type, location, rotation` | Create a new actor in the current level. |
| `spawn_blueprint_actor` | `blueprint_name, actor_name, location, rotation` | Spawn an actor from a Blueprint. |

## material_tools.py (6개)

| 도구 | 인자 | 설명 |
|---|---|---|
| `compile_material` | `material_path` | Recompile and save a Material asset after graph edits. |
| `connect_material_expressions` | `material_path, from_node, to_node, from_output, to_input` | Connect one node's output pin to another node's input pin. |
| `connect_material_property` | `material_path, from_node, property, from_output` | Connect a node's output directly to one of the Material's final output pins. |
| `create_material_expression` | `material_path, expression_type, node_name, pos_x, pos_y, properties` | Create a new node in a Material's graph. |
| `set_material_expression_property` | `material_path, node_name, property_name, value` | Set a property on a previously created node. |
| `set_material_property` | `material_path, property_name, value` | Set a property on the Material asset itself (not a graph node). |

## node_tools.py (24개)

| 도구 | 인자 | 설명 |
|---|---|---|
| `add_blueprint_branch_node` | `blueprint_name, node_position, graph_name` | Add a Branch (if/then/else) node to a Blueprint's graph. |
| `add_blueprint_cast_node` | `blueprint_name, target_class, node_position, graph_name, is_pure` | Add a "Cast To <Class>" node to a Blueprint's graph. |
| `add_blueprint_custom_event_node` | `blueprint_name, event_name, inputs, node_position, graph_name` | Add a Custom Event node to a Blueprint's graph. |
| `add_blueprint_enhanced_input_action_node` | `blueprint_name, action_name, node_position, graph_name` | Add an Enhanced Input action event node to a Blueprint's graph. |
| `add_blueprint_event_dispatcher_binding` | `blueprint_name, dispatcher_name, component_name, owner_blueprint, event_name, node_position, graph_name` | Subscribe to an event dispatcher - the equivalent of the editor's "Assign". |
| `add_blueprint_event_node` | `blueprint_name, event_name, node_position` | Add an event node to a Blueprint's event graph. |
| `add_blueprint_function_node` | `blueprint_name, target, function_name, params, node_position, graph_name` | Add a function call node to a Blueprint's graph. |
| `add_blueprint_get_self_component_reference` | `blueprint_name, component_name, node_position, graph_name` | Add a node that gets a reference to a component owned by the current Blueprint. |
| `add_blueprint_input_action_node` | `blueprint_name, action_name, node_position` | Add an input action event node to a Blueprint's event graph. |
| `add_blueprint_self_reference` | `blueprint_name, node_position, graph_name` | Add a 'Get Self' node to a Blueprint's graph that returns a reference to this actor. |
| `add_blueprint_sequence_node` | `blueprint_name, node_position, graph_name, num_outputs` | Add a Sequence node to a Blueprint's graph. |
| `add_blueprint_struct_node` | `blueprint_name, struct_type, operation, node_position, graph_name` | Add a Make Struct or Break Struct node to a Blueprint's graph. |
| `add_blueprint_variable` | `blueprint_name, variable_name, variable_type, is_exposed, container_type, map_value_type, default_value` | Add a variable to a Blueprint. |
| `add_blueprint_variable_get_node` | `blueprint_name, variable_name, node_position, graph_name, owner_blueprint` | Add a "Get <Variable>" node to a Blueprint's graph. |
| `add_blueprint_variable_set_node` | `blueprint_name, variable_name, node_position, graph_name, owner_blueprint` | Add a "Set <Variable>" node to a Blueprint's graph. |
| `break_blueprint_pin_links` | `blueprint_name, node_id, pin_name, graph_name, direction` | Break all links on a specific pin of a node in a Blueprint's graph. |
| `connect_blueprint_nodes` | `blueprint_name, source_node_id, source_pin, target_node_id, target_pin, graph_name` | Connect two nodes in a Blueprint's graph. |
| `create_blueprint_function` | `blueprint_name, function_name, inputs, outputs` | Create a new function graph on a Blueprint, with typed input and output pins. |
| `delete_blueprint_node` | `blueprint_name, node_id, graph_name` | Delete a node from a Blueprint's graph, breaking all of its pin links first. |
| `delete_blueprint_variable` | `blueprint_name, variable_name` | Delete a member variable from a Blueprint. |
| `find_blueprint_nodes` | `blueprint_name, node_type, event_type, graph_name` | Find nodes in a Blueprint's graph. |
| `list_blueprint_graphs` | `blueprint_name` | List the names of a Blueprint's event graphs, custom function graphs, and collapsed/ |
| `set_blueprint_node_position` | `blueprint_name, node_id, node_position, graph_name` | Move an existing node to a new position in a Blueprint's graph. |
| `set_blueprint_pin_default` | `blueprint_name, node_id, pin_name, value, graph_name` | Set the default value (the literal typed into the pin) on an existing node's input pin. |

## project_tools.py (1개)

| 도구 | 인자 | 설명 |
|---|---|---|
| `create_input_mapping` | `action_name, key, input_type` | Create an input mapping for the project. |

## umg_tools.py (6개)

| 도구 | 인자 | 설명 |
|---|---|---|
| `add_button_to_widget` | `widget_name, button_name, text, position, size, font_size, color, background_color` | Add a Button widget to a UMG Widget Blueprint. |
| `add_text_block_to_widget` | `widget_name, text_block_name, text, position, size, font_size, color` | Add a Text Block widget to a UMG Widget Blueprint. |
| `add_widget_to_viewport` | `widget_name, z_order` | Add a Widget Blueprint instance to the viewport. |
| `bind_widget_event` | `widget_name, widget_component_name, event_name, function_name` | Bind an event on a widget component to a function. |
| `create_umg_widget_blueprint` | `widget_name, parent_class, path` | Create a new UMG Widget Blueprint. |
| `set_text_block_binding` | `widget_name, text_block_name, binding_property, binding_type` | Set up a property binding for a Text Block widget. |

## 어긋난 것

### 플러그인에는 있는데 Python 래퍼가 없는 커맨드

C++은 이 커맨드를 받을 준비가 되어 있지만, 부를 방법이 없어 **도구 목록에 나오지 않습니다.**

- `add_blueprint_get_component_node`
- `create_actor`
- `focus_viewport`
- `set_pawn_properties`
- `take_screenshot`

### 코드에는 있지만 도구로 등록되지 않은 Python 함수

`@mcp.tool()`이 빠져 있어 호출할 수 없습니다. 일부러 꺼 둔 것도 있습니다.

- `set_pawn_properties` (blueprint_tools.py)
- `focus_viewport` (editor_tools.py)

