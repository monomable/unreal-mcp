"""
Blueprint Node Tools for Unreal MCP.

This module provides tools for manipulating Blueprint graph nodes and connections.
"""

import logging
from typing import Dict, List, Any, Optional
from mcp.server.fastmcp import FastMCP, Context

# Get logger
logger = logging.getLogger("UnrealMCP")

def register_blueprint_node_tools(mcp: FastMCP):
    """Register Blueprint node manipulation tools with the MCP server."""
    
    @mcp.tool()
    def add_blueprint_event_node(
        ctx: Context,
        blueprint_name: str,
        event_name: str,
        node_position = None
    ) -> Dict[str, Any]:
        """
        Add an event node to a Blueprint's event graph.
        
        Args:
            blueprint_name: Name of the target Blueprint
            event_name: Name of the event. Use 'Receive' prefix for standard events:
                       - 'ReceiveBeginPlay' for Begin Play
                       - 'ReceiveTick' for Tick
                       - etc.
            node_position: Optional [X, Y] position in the graph
            
        Returns:
            Response containing the node ID and success status
        """
        from unreal_mcp_server import get_unreal_connection
        
        try:
            # Handle default value within the method body
            if node_position is None:
                node_position = [0, 0]
            
            params = {
                "blueprint_name": blueprint_name,
                "event_name": event_name,
                "node_position": node_position
            }
            
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            
            logger.info(f"Adding event node '{event_name}' to blueprint '{blueprint_name}'")
            response = unreal.send_command("add_blueprint_event_node", params)
            
            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}
            
            logger.info(f"Event node creation response: {response}")
            return response
            
        except Exception as e:
            error_msg = f"Error adding event node: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}
    
    @mcp.tool()
    def add_blueprint_input_action_node(
        ctx: Context,
        blueprint_name: str,
        action_name: str,
        node_position = None
    ) -> Dict[str, Any]:
        """
        Add an input action event node to a Blueprint's event graph.
        
        Args:
            blueprint_name: Name of the target Blueprint
            action_name: Name of the input action to respond to
            node_position: Optional [X, Y] position in the graph
            
        Returns:
            Response containing the node ID and success status
        """
        from unreal_mcp_server import get_unreal_connection
        
        try:
            # Handle default value within the method body
            if node_position is None:
                node_position = [0, 0]
            
            params = {
                "blueprint_name": blueprint_name,
                "action_name": action_name,
                "node_position": node_position
            }
            
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            
            logger.info(f"Adding input action node for '{action_name}' to blueprint '{blueprint_name}'")
            response = unreal.send_command("add_blueprint_input_action_node", params)
            
            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}
            
            logger.info(f"Input action node creation response: {response}")
            return response
            
        except Exception as e:
            error_msg = f"Error adding input action node: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}
    
    @mcp.tool()
    def add_blueprint_function_node(
        ctx: Context,
        blueprint_name: str,
        target: str,
        function_name: str,
        params = None,
        node_position = None,
        graph_name: str = None
    ) -> Dict[str, Any]:
        """
        Add a function call node to a Blueprint's graph.

        Args:
            blueprint_name: Name of the target Blueprint
            target: Target object for the function. "self", a component name, an engine
                    class (e.g. "KismetArrayLibrary", "KismetMathLibrary"), or a Blueprint
                    asset name (e.g. "BP_MalePlayer") to call its functions and custom events.
            function_name: Name of the function to call
            params: Optional parameters to set on the function node
            node_position: Optional [X, Y] position in the graph
            graph_name: Optional name of a custom function graph to target (e.g. "Enable").
                        Defaults to the main EventGraph if omitted.

        Returns:
            Response containing the node ID and success status
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            # Handle default values within the method body
            if params is None:
                params = {}
            if node_position is None:
                node_position = [0, 0]

            command_params = {
                "blueprint_name": blueprint_name,
                "target": target,
                "function_name": function_name,
                "params": params,
                "node_position": node_position,
                "graph_name": graph_name
            }
            
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            
            logger.info(f"Adding function node '{function_name}' to blueprint '{blueprint_name}'")
            response = unreal.send_command("add_blueprint_function_node", command_params)
            
            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}
            
            logger.info(f"Function node creation response: {response}")
            return response
            
        except Exception as e:
            error_msg = f"Error adding function node: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}
            
    @mcp.tool()
    def connect_blueprint_nodes(
        ctx: Context,
        blueprint_name: str,
        source_node_id: str,
        source_pin: str,
        target_node_id: str,
        target_pin: str,
        graph_name: str = None
    ) -> Dict[str, Any]:
        """
        Connect two nodes in a Blueprint's graph.

        Args:
            blueprint_name: Name of the target Blueprint
            source_node_id: ID of the source node
            source_pin: Name of the output pin on the source node
            target_node_id: ID of the target node
            target_pin: Name of the input pin on the target node
            graph_name: Optional name of a custom function graph to target (e.g. "Enable").
                        Defaults to the main EventGraph if omitted.

        Returns:
            Response indicating success or failure
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            params = {
                "blueprint_name": blueprint_name,
                "source_node_id": source_node_id,
                "source_pin": source_pin,
                "target_node_id": target_node_id,
                "target_pin": target_pin,
                "graph_name": graph_name
            }
            
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            
            logger.info(f"Connecting nodes in blueprint '{blueprint_name}'")
            response = unreal.send_command("connect_blueprint_nodes", params)
            
            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}
            
            logger.info(f"Node connection response: {response}")
            return response
            
        except Exception as e:
            error_msg = f"Error connecting nodes: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}
    
    @mcp.tool()
    def add_blueprint_variable(
        ctx: Context,
        blueprint_name: str,
        variable_name: str,
        variable_type: str,
        is_exposed: bool = False,
        container_type: str = None,
        map_value_type: str = None,
        default_value: str = None
    ) -> Dict[str, Any]:
        """
        Add a variable to a Blueprint.

        Args:
            blueprint_name: Name of the target Blueprint
            variable_name: Name of the variable
            variable_type: Type of the variable.
                Primitives: Boolean, Byte, Integer, Integer64, Float, String, Name, Text.
                Built-in structs: Vector, Vector2D, Rotator, Transform, LinearColor, Color.
                Asset-backed, by full path or bare asset name:
                    "Struct:S_PlayerSaveData" / "Struct:/Game/Dev/Data/S_PlayerSaveData"
                    "Enum:E_FlightPhase"
                    "Object:/Script/Engine.StaticMesh" / "Object:BP_MalePlayer"
                    "Class:...", "SoftObject:...", "SoftClass:...", "Interface:..."
                Shorthand "Name[]" equals type "Name" with container_type "Array".
            is_exposed: Whether to expose the variable to the editor
            container_type: None/"Array"/"Set"/"Map" (default: a single value)
            map_value_type: Value type when container_type is "Map"
            default_value: Literal default, in the string form the editor stores

        Returns:
            The created variable plus the resolved pin_category / pin_sub_category /
            container, so the caller can confirm the type came out as intended.
        """
        from unreal_mcp_server import get_unreal_connection
        
        try:
            params = {
                "blueprint_name": blueprint_name,
                "variable_name": variable_name,
                "variable_type": variable_type,
                "is_exposed": is_exposed
            }
            if container_type is not None:
                params["container_type"] = container_type
            if map_value_type is not None:
                params["map_value_type"] = map_value_type
            if default_value is not None:
                params["default_value"] = default_value
            
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            
            logger.info(f"Adding variable '{variable_name}' to blueprint '{blueprint_name}'")
            response = unreal.send_command("add_blueprint_variable", params)
            
            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}
            
            logger.info(f"Variable creation response: {response}")
            return response
            
        except Exception as e:
            error_msg = f"Error adding variable: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}
    
    @mcp.tool()
    def add_blueprint_get_self_component_reference(
        ctx: Context,
        blueprint_name: str,
        component_name: str,
        node_position = None,
        graph_name: str = None
    ) -> Dict[str, Any]:
        """
        Add a node that gets a reference to a component owned by the current Blueprint.
        This creates a node similar to what you get when dragging a component from the Components panel.

        Args:
            blueprint_name: Name of the target Blueprint
            component_name: Name of the component to get a reference to
            node_position: Optional [X, Y] position in the graph
            graph_name: Optional name of a custom function graph to target (e.g. "Enable").
                        Defaults to the main EventGraph if omitted.

        Returns:
            Response containing the node ID and success status
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            # Handle None case explicitly in the function
            if node_position is None:
                node_position = [0, 0]

            params = {
                "blueprint_name": blueprint_name,
                "component_name": component_name,
                "node_position": node_position,
                "graph_name": graph_name
            }
            
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            
            logger.info(f"Adding self component reference node for '{component_name}' to blueprint '{blueprint_name}'")
            response = unreal.send_command("add_blueprint_get_self_component_reference", params)
            
            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}
            
            logger.info(f"Self component reference node creation response: {response}")
            return response
            
        except Exception as e:
            error_msg = f"Error adding self component reference node: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}
    
    @mcp.tool()
    def add_blueprint_self_reference(
        ctx: Context,
        blueprint_name: str,
        node_position = None,
        graph_name: str = None
    ) -> Dict[str, Any]:
        """
        Add a 'Get Self' node to a Blueprint's graph that returns a reference to this actor.

        Args:
            blueprint_name: Name of the target Blueprint
            node_position: Optional [X, Y] position in the graph
            graph_name: Optional name of a custom function graph to target (e.g. "Enable").
                        Defaults to the main EventGraph if omitted.

        Returns:
            Response containing the node ID and success status
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            if node_position is None:
                node_position = [0, 0]

            params = {
                "blueprint_name": blueprint_name,
                "node_position": node_position,
                "graph_name": graph_name
            }
            
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            
            logger.info(f"Adding self reference node to blueprint '{blueprint_name}'")
            response = unreal.send_command("add_blueprint_self_reference", params)
            
            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}
            
            logger.info(f"Self reference node creation response: {response}")
            return response
            
        except Exception as e:
            error_msg = f"Error adding self reference node: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}
    
    @mcp.tool()
    def add_blueprint_branch_node(
        ctx: Context,
        blueprint_name: str,
        node_position = None,
        graph_name: str = None
    ) -> Dict[str, Any]:
        """
        Add a Branch (if/then/else) node to a Blueprint's graph.

        Wire a bool into the "Condition" pin, and exec into "execute". Output exec pins
        are "then" (condition true) and "else" (condition false).

        Args:
            blueprint_name: Name of the target Blueprint
            node_position: Optional [X, Y] position in the graph
            graph_name: Optional name of a custom function graph to target (e.g. "Enable").
                        Defaults to the main EventGraph if omitted.

        Returns:
            Response containing the node ID and success status
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            if node_position is None:
                node_position = [0, 0]

            params = {
                "blueprint_name": blueprint_name,
                "node_position": node_position,
                "graph_name": graph_name
            }

            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}

            logger.info(f"Adding branch node to blueprint '{blueprint_name}'")
            response = unreal.send_command("add_blueprint_branch_node", params)

            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}

            logger.info(f"Branch node creation response: {response}")
            return response

        except Exception as e:
            error_msg = f"Error adding branch node: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}

    @mcp.tool()
    def add_blueprint_sequence_node(
        ctx: Context,
        blueprint_name: str,
        node_position = None,
        graph_name: str = None,
        num_outputs: int = 2
    ) -> Dict[str, Any]:
        """
        Add a Sequence node to a Blueprint's graph.

        Wire exec into "execute". Output exec pins are "then_0", "then_1", ... up to
        num_outputs - 1, each firing in order on the same call.

        Args:
            blueprint_name: Name of the target Blueprint
            node_position: Optional [X, Y] position in the graph
            graph_name: Optional name of a custom function graph to target (e.g. "Enable").
                        Defaults to the main EventGraph if omitted.
            num_outputs: Number of "then_N" output exec pins (minimum 2, default 2)

        Returns:
            Response containing the node ID and success status
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            if node_position is None:
                node_position = [0, 0]

            params = {
                "blueprint_name": blueprint_name,
                "node_position": node_position,
                "graph_name": graph_name,
                "num_outputs": max(2, num_outputs)
            }

            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}

            logger.info(f"Adding sequence node to blueprint '{blueprint_name}'")
            response = unreal.send_command("add_blueprint_sequence_node", params)

            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}

            logger.info(f"Sequence node creation response: {response}")
            return response

        except Exception as e:
            error_msg = f"Error adding sequence node: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}

    @mcp.tool()
    def find_blueprint_nodes(
        ctx: Context,
        blueprint_name: str,
        node_type = None,
        event_type = None,
        graph_name: str = None
    ) -> Dict[str, Any]:
        """
        Find nodes in a Blueprint's graph.

        Args:
            blueprint_name: Name of the target Blueprint
            node_type: Type of node to find. "Event" requires event_type. "All" returns every
                       node in the graph with full details (class, title, pins, and their
                       linked connections) - use this to inspect an existing custom function
                       (e.g. "Enable") before editing it.
            event_type: Optional specific event type to find (BeginPlay, Tick, etc.), required when node_type="Event"
            graph_name: Optional name of a custom function graph, or a collapsed/composite
                        ("folded") sub-graph nested inside any event/function graph, to target
                        (e.g. "Enable", or the name of a folded node group from
                        list_blueprint_graphs' "composite_graphs"). Defaults to the main
                        EventGraph if omitted.

        Returns:
            Response containing array of found node IDs (or full node/pin dump for "All") and success status
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            params = {
                "blueprint_name": blueprint_name,
                "node_type": node_type,
                "event_type": event_type,
                "graph_name": graph_name
            }
            
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            
            logger.info(f"Finding nodes in blueprint '{blueprint_name}'")
            response = unreal.send_command("find_blueprint_nodes", params)
            
            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}
            
            logger.info(f"Node find response: {response}")
            return response
            
        except Exception as e:
            error_msg = f"Error finding nodes: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}
    
    @mcp.tool()
    def list_blueprint_graphs(
        ctx: Context,
        blueprint_name: str
    ) -> Dict[str, Any]:
        """
        List the names of a Blueprint's event graphs, custom function graphs, and collapsed/
        composite ("folded") sub-graphs nested inside them.
        Use this to confirm the exact name of a custom function (e.g. "Enable") or a folded
        node group before targeting it with graph_name in other node tools.

        Args:
            blueprint_name: Name of the target Blueprint

        Returns:
            Response containing "event_graphs", "function_graphs", and "composite_graphs"
            name arrays. Entries in "composite_graphs" are collapsed/folded node groups found
            anywhere inside the event/function graphs (including nested inside other
            composites) - pass their name as graph_name to inspect what's folded inside.
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            params = {
                "blueprint_name": blueprint_name
            }

            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}

            logger.info(f"Listing graphs in blueprint '{blueprint_name}'")
            response = unreal.send_command("list_blueprint_graphs", params)

            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}

            logger.info(f"List graphs response: {response}")
            return response

        except Exception as e:
            error_msg = f"Error listing blueprint graphs: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}

    @mcp.tool()
    def add_blueprint_variable_get_node(
        ctx: Context,
        blueprint_name: str,
        variable_name: str,
        node_position = None,
        graph_name: str = None,
        owner_blueprint: str = None
    ) -> Dict[str, Any]:
        """
        Add a "Get <Variable>" node to a Blueprint's graph.

        Args:
            blueprint_name: Name of the target Blueprint
            variable_name: Name of the variable to get
            node_position: Optional [X, Y] position in the graph
            graph_name: Optional name of a custom function graph to target (e.g. "Enable").
                        Defaults to the main EventGraph if omitted.
            owner_blueprint: Optional name of a different Blueprint that actually declares the
                              variable (e.g. a sibling component like "AC_PlayerStatus"). When set,
                              the created node references the variable on that class instead of on
                              blueprint_name, and gets a "Target" pin that must be wired to a
                              reference to that component/object. Omit this to get a variable
                              declared directly on blueprint_name itself.

        Returns:
            Response containing the node ID and success status
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            if node_position is None:
                node_position = [0, 0]

            params = {
                "blueprint_name": blueprint_name,
                "variable_name": variable_name,
                "node_position": node_position,
                "graph_name": graph_name,
                "owner_blueprint": owner_blueprint
            }

            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}

            logger.info(f"Adding Get '{variable_name}' node to blueprint '{blueprint_name}'")
            response = unreal.send_command("add_blueprint_variable_get_node", params)

            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}

            logger.info(f"Variable get node creation response: {response}")
            return response

        except Exception as e:
            error_msg = f"Error adding variable get node: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}

    @mcp.tool()
    def add_blueprint_variable_set_node(
        ctx: Context,
        blueprint_name: str,
        variable_name: str,
        node_position = None,
        graph_name: str = None,
        owner_blueprint: str = None
    ) -> Dict[str, Any]:
        """
        Add a "Set <Variable>" node to a Blueprint's graph.

        Args:
            blueprint_name: Name of the target Blueprint
            variable_name: Name of the variable to set
            node_position: Optional [X, Y] position in the graph
            graph_name: Optional name of a custom function graph to target (e.g. "Enable").
                        Defaults to the main EventGraph if omitted.
            owner_blueprint: Optional name of a different Blueprint that actually declares the
                              variable (e.g. a sibling component like "AC_PlayerStatus"). When set,
                              the created node references the variable on that class instead of on
                              blueprint_name, and gets a "Target" pin that must be wired to a
                              reference to that component/object. Omit this to set a variable
                              declared directly on blueprint_name itself.

        Returns:
            Response containing the node ID and success status
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            if node_position is None:
                node_position = [0, 0]

            params = {
                "blueprint_name": blueprint_name,
                "variable_name": variable_name,
                "node_position": node_position,
                "graph_name": graph_name,
                "owner_blueprint": owner_blueprint
            }

            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}

            logger.info(f"Adding Set '{variable_name}' node to blueprint '{blueprint_name}'")
            response = unreal.send_command("add_blueprint_variable_set_node", params)

            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}

            logger.info(f"Variable set node creation response: {response}")
            return response

        except Exception as e:
            error_msg = f"Error adding variable set node: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}

    @mcp.tool()
    def break_blueprint_pin_links(
        ctx: Context,
        blueprint_name: str,
        node_id: str,
        pin_name: str,
        graph_name: str = None,
        direction: str = None
    ) -> Dict[str, Any]:
        """
        Break all links on a specific pin of a node in a Blueprint's graph.
        Use this before wiring a new source into an input pin (or a new target out of
        an output pin) that already has an existing connection, so the old link doesn't
        remain alongside the new one.

        Args:
            blueprint_name: Name of the target Blueprint
            node_id: ID of the node that owns the pin
            pin_name: Name of the pin to disconnect
            graph_name: Optional name of a custom function graph to target (e.g. "Enable").
                        Defaults to the main EventGraph if omitted.
            direction: Optional "Input" or "Output" to disambiguate identically-named pins

        Returns:
            Response indicating success or failure
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            params = {
                "blueprint_name": blueprint_name,
                "node_id": node_id,
                "pin_name": pin_name,
                "graph_name": graph_name,
                "direction": direction
            }

            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}

            logger.info(f"Breaking pin links on node '{node_id}' pin '{pin_name}' in blueprint '{blueprint_name}'")
            response = unreal.send_command("break_blueprint_pin_links", params)

            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}

            logger.info(f"Break pin links response: {response}")
            return response

        except Exception as e:
            error_msg = f"Error breaking pin links: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}

    @mcp.tool()
    def set_blueprint_pin_default(
        ctx: Context,
        blueprint_name: str,
        node_id: str,
        pin_name: str,
        value: str,
        graph_name: str = None
    ) -> Dict[str, Any]:
        """
        Set the default value (the literal typed into the pin) on an existing node's input pin.
        Use this instead of deleting the node and re-adding it with different params - that
        loses every connection on the node and they all have to be wired again.

        Args:
            blueprint_name: Name of the target Blueprint
            node_id: ID of the node that owns the pin (the GUID from find_blueprint_nodes)
            pin_name: Name of the input pin to write
            value: The literal, always as a string. "5", "2.5", "true", "Hello",
                   an enum entry name, or - for object/class pins - a full object path
                   ("/Game/Blueprints/BP_Door.BP_Door_C") or the exact asset name.
                   Pass "None" to clear an object pin.
            graph_name: Optional name of a custom function graph to target (e.g. "Enable").
                        Defaults to the main EventGraph if omitted.

        Returns:
            Response with the value that actually landed on the pin, which the editor may
            have normalised. Refused if the pin is connected (a connected pin ignores its
            default), if the pin is an execution pin, or if there is no such input pin -
            in which case the message lists the node's input pin names.
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            params = {
                "blueprint_name": blueprint_name,
                "node_id": node_id,
                "pin_name": pin_name,
                "value": value,
                "graph_name": graph_name
            }

            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}

            logger.info(f"Setting default on node '{node_id}' pin '{pin_name}' in blueprint '{blueprint_name}'")
            response = unreal.send_command("set_blueprint_pin_default", params)

            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}

            logger.info(f"Set pin default response: {response}")
            return response

        except Exception as e:
            error_msg = f"Error setting pin default: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}

    @mcp.tool()
    def delete_blueprint_node(
        ctx: Context,
        blueprint_name: str,
        node_id: str,
        graph_name: str = None
    ) -> Dict[str, Any]:
        """
        Delete a node from a Blueprint's graph, breaking all of its pin links first.

        Args:
            blueprint_name: Name of the target Blueprint
            node_id: ID of the node to delete
            graph_name: Optional name of a custom function graph to target (e.g. "Enable").
                        Defaults to the main EventGraph if omitted.

        Returns:
            Response indicating success or failure
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            params = {
                "blueprint_name": blueprint_name,
                "node_id": node_id,
                "graph_name": graph_name
            }

            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}

            logger.info(f"Deleting node '{node_id}' in blueprint '{blueprint_name}'")
            response = unreal.send_command("delete_blueprint_node", params)

            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}

            logger.info(f"Delete node response: {response}")
            return response

        except Exception as e:
            error_msg = f"Error deleting node: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}

    @mcp.tool()
    def set_blueprint_node_position(
        ctx: Context,
        blueprint_name: str,
        node_id: str,
        node_position,
        graph_name: str = None
    ) -> Dict[str, Any]:
        """
        Move an existing node to a new position in a Blueprint's graph.

        Args:
            blueprint_name: Name of the target Blueprint
            node_id: ID of the node to move
            node_position: [X, Y] position to move the node to
            graph_name: Optional name of a custom function graph to target (e.g. "Enable").
                        Defaults to the main EventGraph if omitted.

        Returns:
            Response containing the node ID and the position it was moved to
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            params = {
                "blueprint_name": blueprint_name,
                "node_id": node_id,
                "node_position": node_position,
                "graph_name": graph_name
            }

            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}

            logger.info(f"Moving node '{node_id}' in blueprint '{blueprint_name}' to {node_position}")
            response = unreal.send_command("set_blueprint_node_position", params)

            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}

            logger.info(f"Set node position response: {response}")
            return response

        except Exception as e:
            error_msg = f"Error setting node position: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}

    @mcp.tool()
    def delete_blueprint_variable(
        ctx: Context,
        blueprint_name: str,
        variable_name: str
    ) -> Dict[str, Any]:
        """
        Delete a member variable from a Blueprint.

        Existing Get/Set nodes for that variable are left behind as error nodes,
        exactly as deleting it in the editor does. The response reports how many
        there were in orphaned_node_count, so they can be fixed or removed.

        Args:
            blueprint_name: Name of the target Blueprint
            variable_name: Name of the variable to remove

        Returns:
            Response with a deleted flag and orphaned_node_count
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}

            params = {
                "blueprint_name": blueprint_name,
                "variable_name": variable_name
            }

            logger.info(f"Deleting variable '{variable_name}' from blueprint '{blueprint_name}'")
            response = unreal.send_command("delete_blueprint_variable", params)

            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}

            return response

        except Exception as e:
            error_msg = f"Error deleting variable: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}

    @mcp.tool()
    def create_blueprint_function(
        ctx: Context,
        blueprint_name: str,
        function_name: str,
        inputs: List[Dict[str, Any]] = None,
        outputs: List[Dict[str, Any]] = None
    ) -> Dict[str, Any]:
        """
        Create a new function graph on a Blueprint, with typed input and output pins.

        Use this instead of a custom event whenever the function must RETURN a value:
        custom events cannot have outputs.

        The new graph contains a wired entry -> result pair, so it compiles right away.
        Fill in the body afterwards with the node tools, passing graph_name=function_name.

        Args:
            blueprint_name: Name of the target Blueprint
            function_name: Name of the new function (must not already exist)
            inputs: List of {"name": str, "type": str, "container_type": str (optional),
                    "map_value_type": str (optional)}
            outputs: Same shape as inputs

        Type strings accept:
                Primitives: Boolean, Byte, Integer, Integer64, Float, String, Name, Text.
                Built-in structs: Vector, Vector2D, Rotator, Transform, LinearColor, Color.
                Asset-backed, by full path or bare asset name:
                    "Struct:S_PlayerSaveData" / "Struct:/Game/Dev/Data/S_PlayerSaveData"
                    "Enum:E_FlightPhase"
                    "Object:/Script/Engine.StaticMesh" / "Object:BP_MalePlayer"
                    "Class:...", "SoftObject:...", "SoftClass:...", "Interface:..."
                Shorthand "Name[]" equals type "Name" with container_type "Array".

        Returns:
            Response with the created graph name and the input/output names added
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}

            params = {
                "blueprint_name": blueprint_name,
                "function_name": function_name,
                "inputs": inputs or [],
                "outputs": outputs or []
            }

            logger.info(f"Creating function '{function_name}' on blueprint '{blueprint_name}'")
            response = unreal.send_command("create_blueprint_function", params)

            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}

            return response

        except Exception as e:
            error_msg = f"Error creating blueprint function: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}

    @mcp.tool()
    def add_blueprint_struct_node(
        ctx: Context,
        blueprint_name: str,
        struct_type: str,
        operation: str,
        node_position: list = None,
        graph_name: str = None
    ) -> Dict[str, Any]:
        """
        Add a Make Struct or Break Struct node to a Blueprint's graph.

        Make gives one input pin per struct field plus a struct output.
        Break takes a struct input and gives one output pin per field.

        Args:
            blueprint_name: Name of the target Blueprint
            struct_type: Struct asset name, full path, or "Struct:Name"
            operation: "Make" or "Break"
            node_position: Optional [X, Y] position in the graph
            graph_name: Optional custom function graph to target; defaults to EventGraph

        Returns:
            Response with the node ID and the names of every pin it created,
            so the field pins can be wired straight away.
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}

            params = {
                "blueprint_name": blueprint_name,
                "struct_type": struct_type,
                "operation": operation,
                "graph_name": graph_name
            }
            if node_position is not None:
                params["node_position"] = node_position

            logger.info(f"Adding {operation} Struct node for '{struct_type}' in '{blueprint_name}'")
            response = unreal.send_command("add_blueprint_struct_node", params)

            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}

            return response

        except Exception as e:
            error_msg = f"Error adding struct node: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}

    @mcp.tool()
    def add_blueprint_cast_node(
        ctx: Context,
        blueprint_name: str,
        target_class: str,
        node_position: list = None,
        graph_name: str = None,
        is_pure: bool = False
    ) -> Dict[str, Any]:
        """
        Add a "Cast To <Class>" node to a Blueprint's graph.

        Needed whenever a generic reference (GetOwner, GetPlayerPawn, an Actor pin)
        has to be narrowed before calling a Blueprint's own functions on it.

        Args:
            blueprint_name: Name of the target Blueprint
            target_class: Class to cast to. A Blueprint asset name ("BP_MalePlayer"),
                          a generated class name ("BP_MalePlayer_C"), or an engine
                          class path ("/Script/Engine.Character").
            node_position: Optional [X, Y] position in the graph
            graph_name: Optional custom function graph to target; defaults to EventGraph
            is_pure: True makes it a pure cast (no exec pins, no Cast Failed branch)

        Returns:
            Response with the node ID and the names of its pins, including the
            "As<Class>" output to wire onward.
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}

            params = {
                "blueprint_name": blueprint_name,
                "target_class": target_class,
                "graph_name": graph_name,
                "is_pure": is_pure
            }
            if node_position is not None:
                params["node_position"] = node_position

            logger.info(f"Adding Cast To {target_class} node in '{blueprint_name}'")
            response = unreal.send_command("add_blueprint_cast_node", params)

            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}

            return response

        except Exception as e:
            error_msg = f"Error adding cast node: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}

    @mcp.tool()
    def add_blueprint_custom_event_node(
        ctx: Context,
        blueprint_name: str,
        event_name: str,
        inputs: list = None,
        node_position: list = None,
        graph_name: str = None
    ) -> Dict[str, Any]:
        """
        Add a Custom Event node to a Blueprint's graph.

        Custom events are the entry points you call from other graphs, from a timer,
        or from a bound event dispatcher. Previously these had to be placed by hand
        in the editor.

        Args:
            blueprint_name: Name of the target Blueprint
            event_name: Name of the custom event (e.g. "HandleDoorOpened").
                        If an event of that name already exists in the graph it is
                        returned instead of creating a duplicate.
            inputs: Optional list of parameter dicts, each {"name": ..., "type": ...}
                    with optional "container_type" ("Array"/"Set"/"Map") and
                    "map_value_type". Type strings are the same ones
                    create_blueprint_function takes (Boolean, Integer, Name,
                    "Struct:S_Foo", "Enum:E_Foo", "Object:BP_Foo", ...).
                    On an event node these appear as OUTPUT pins.
            node_position: Optional [X, Y] position in the graph
            graph_name: Optional graph to target; defaults to EventGraph

        Returns:
            Response with node_id, event_name, already_existed and the input pin names.
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}

            params = {
                "blueprint_name": blueprint_name,
                "event_name": event_name,
                "graph_name": graph_name
            }
            if inputs is not None:
                params["inputs"] = inputs
            if node_position is not None:
                params["node_position"] = node_position

            logger.info(f"Adding custom event '{event_name}' to '{blueprint_name}'")
            response = unreal.send_command("add_blueprint_custom_event_node", params)

            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}

            return response

        except Exception as e:
            error_msg = f"Error adding custom event node: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}

    @mcp.tool()
    def add_blueprint_event_dispatcher_binding(
        ctx: Context,
        blueprint_name: str,
        dispatcher_name: str,
        component_name: str = None,
        owner_blueprint: str = None,
        event_name: str = None,
        node_position: list = None,
        graph_name: str = None
    ) -> Dict[str, Any]:
        """
        Subscribe to an event dispatcher - the equivalent of the editor's "Assign".

        Creates a Bind Event (Add Delegate) node plus a Custom Event whose signature
        matches the dispatcher, wires the delegate pin between them, and - when the
        dispatcher lives on a component - wires a reference to that component into
        the Add Delegate node's self pin.

        The Add Delegate node's exec pin is left unconnected on purpose: drive it
        from BeginPlay (or wherever the binding should happen) with
        connect_blueprint_nodes, using the returned add_delegate_node_id.

        Args:
            blueprint_name: Blueprint the nodes are placed in (e.g. "BP_GameMode")
            dispatcher_name: Name of the dispatcher (e.g. "OnHealthChanged").
                             If it is not found, the error lists the dispatchers that
                             class does have.
            component_name: Component on blueprint_name that owns the dispatcher
                            (e.g. "HealthComponent"). Its class is used to look the
                            dispatcher up, and a Get node for it is wired to self.
            owner_blueprint: Explicit class that declares the dispatcher, when it is
                             neither self nor a component variable.
            event_name: Name for the bound custom event. Defaults to
                        "Handle<dispatcher_name>". An existing event of that name is
                        reused rather than duplicated.
            node_position: Optional [X, Y] position for the Add Delegate node
            graph_name: Optional graph to target; defaults to EventGraph

        Returns:
            Response with event_node_id, add_delegate_node_id, event_name,
            dispatcher_owner, event_output_pins and whether each pin got linked.
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}

            params = {
                "blueprint_name": blueprint_name,
                "dispatcher_name": dispatcher_name,
                "graph_name": graph_name
            }
            if component_name is not None:
                params["component_name"] = component_name
            if owner_blueprint is not None:
                params["owner_blueprint"] = owner_blueprint
            if event_name is not None:
                params["event_name"] = event_name
            if node_position is not None:
                params["node_position"] = node_position

            logger.info(f"Binding dispatcher '{dispatcher_name}' in '{blueprint_name}'")
            response = unreal.send_command("add_blueprint_event_dispatcher_binding", params)

            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}

            return response

        except Exception as e:
            error_msg = f"Error binding event dispatcher: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}

    @mcp.tool()
    def add_blueprint_enhanced_input_action_node(
        ctx: Context,
        blueprint_name: str,
        action_name: str,
        node_position: list = None,
        graph_name: str = None
    ) -> Dict[str, Any]:
        """
        Add an Enhanced Input action event node to a Blueprint's graph.

        This is the node you get by dropping an Input Action asset into a graph:
        it fires Triggered/Started/Completed for that action. Use it, not
        add_blueprint_input_action_node, in any project on Enhanced Input --
        that older tool makes a legacy UK2Node_InputAction, which never fires
        when the project drives input through Input Mapping Contexts.

        The node type belongs to the EnhancedInput plugin, which the MCP plugin
        does not link against -- it is resolved at runtime instead, so UnrealMCP
        still builds and loads with EnhancedInput switched off. Only this one
        command stops working there, and it says so.

        Args:
            blueprint_name: Name of the target Blueprint
            action_name: The Input Action asset -- a bare name ("IA_Jump") or a
                         content path ("/Game/Input/IA_Jump"). If it is not found,
                         the error lists the Input Actions the project does have.
            node_position: Optional [X, Y] position in the graph
            graph_name: Optional graph to target; defaults to EventGraph

        Returns:
            Response with node_id, action_name, action_path, already_existed and
            the node's pin names (Triggered, Started, Ongoing, Canceled,
            Completed, ActionValue, ElapsedSeconds, TriggeredSeconds, InputAction).
            A node for the same action already in the graph is returned rather
            than duplicated, since a duplicate would fail to compile.
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}

            params = {
                "blueprint_name": blueprint_name,
                "action_name": action_name,
                "graph_name": graph_name
            }
            if node_position is not None:
                params["node_position"] = node_position

            logger.info(f"Adding Enhanced Input node for '{action_name}' in '{blueprint_name}'")
            response = unreal.send_command("add_blueprint_enhanced_input_action_node", params)

            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}

            return response

        except Exception as e:
            error_msg = f"Error adding enhanced input action node: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}

    logger.info("Blueprint node tools registered successfully")
