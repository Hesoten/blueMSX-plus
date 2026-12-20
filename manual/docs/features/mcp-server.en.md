# MCP Server

blueMSX+ includes the MCP server `bluemsx-mcp.exe`. MCP (Model Context Protocol) is a way for AI agents to use external tools. When you register this server with an AI agent such as Claude Code, the agent can look inside the MSX being emulated and operate the MSX. For example, you can ask it to find where a program stops, search for variables in memory, set breakpoints, type keys, or read the screen.

An agent can connect only when you allow it from the blueMSX+ menu or with a startup option. Connections are accepted only from programs on the same PC.

## Requirements { #requirements }

- blueMSX+ itself (`blueMSX+.exe`)
- `bluemsx-mcp.exe` (included in the `Tools` folder of blueMSX+)
- An MCP client (Claude Code or another)

## Registering with an MCP client { #registering-with-an-mcp-client }

For Claude Code, register the server with the following command (change the path to match where blueMSX+ is installed).

```
claude mcp add --scope user bluemsx -- "C:\blueMSX+\Tools\bluemsx-mcp.exe"
```

For other clients, register `bluemsx-mcp.exe` as a local command (stdio) server with no arguments.

```json
{
  "mcpServers": {
    "bluemsx": { "command": "C:\\blueMSX+\\Tools\\bluemsx-mcp.exe" }
  }
}
```

You can also ask the agent to do the registration. In that case, give the agent the path of the included document `Tools/bluemsx-mcp.md`.

## Allowing connections { #allowing-connections }

To connect an agent to a running blueMSX+, select the access level in the submenu [Tools] → [Agent Control].

![The Agent Control submenu](../assets/features/menu-agent-control.en.png)

| Setting | What the agent can do |
| --- | --- |
| Off | Nothing. All connections are refused (default) |
| Read Only | Pause the machine and look at its internal state (memory, registers, slot layout, banks, screen), search for values in memory, load symbol files, and so on |
| Full | All operations (changing memory and registers, switching banks, typing keys and so on) |

The access level set in the menu is saved and used again at the next startup. Lowering the level takes effect immediately, and changing it to [Off] also disconnects agents that are connected.

When an agent pauses the machine under [Read Only], the agent cannot resume it. Resume it with [Emulation] → [Run] (`F9`).

You can also give access with a startup option. When you start blueMSX+ with `/agentcontrol full` (Full) or `/agentcontrol read` (Read Only), that access level applies only to that run, and the saved setting does not change. With `/hidden`, blueMSX+ starts without showing its window (see [Command Line](../reference/command-line.md)).

## Checking what the agent did { #checking-what-the-agent-did }

Select [Tools] → [Agent Control] → [Agent Activity...] to show a list of the operations the agent performed. Each line records the time, the client that connected, the operation, the target, and the result (such as the values before and after a write). Refused operations, failed operations and writes that did not change memory are shown with the whole line in orange.

![The Agent Activity window](../assets/features/agent-history.en.png)

Some read operations, such as reading registers, slots and the VDP, are not shown in the history.

## Files created { #files-created }

Files related to Agent Control are created in the `%LOCALAPPDATA%\blueMSXplus\agent` folder. They are not created in the blueMSX+ folder.

| File | Description |
| --- | --- |
| `instance-<pid>.json` | The port number and token for connecting, the access level and the machine name. Created when the access level is [Read Only] or [Full], and deleted when it is changed to [Off] and when blueMSX+ exits |
| `screen-<pid>.png` | A screenshot taken without a specified save location. It is overwritten each time one is taken |

## More information { #more-information }

For details such as how to pass symbol files, the list of mappers that support the bank features, what an agent cannot do, and troubleshooting, see `Tools/bluemsx-mcp.md` in the release archive ([`blueMSX/McpServer/README.md`](https://github.com/Hesoten/blueMSX-plus/blob/main/blueMSX/McpServer/README.md) in the source code). The second half is technical information for AI agents.
