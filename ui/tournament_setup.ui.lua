return {
  api_version = 1,
  root = {
    type = "padding",
    padding = 16,
    children = {
      {
        type = "column",
        spacing = 24,
        children = {
          {
            type = "form_field",
            label = { message = "Tournament name", context = "Tournament name label" },
            binding = "tournament_name",
            rules = {
              {
                type = "nonblank",
                message = {
                  message = "Tournament names must be from 1 to 128 UTF-8 bytes.",
                  context = "Tournament name validation",
                },
              },
              {
                type = "max_bytes",
                maximum = 128,
                message = {
                  message = "Tournament names must be from 1 to 128 UTF-8 bytes.",
                  context = "Tournament name validation",
                },
              },
            },
            children = {
              {
                type = "text_field",
                value = "Tournament",
                binding = "tournament_name",
                placeholder = {
                  message = "Enter tournament name",
                  context = "Tournament name hint",
                },
                accessible_name = {
                  message = "Tournament name",
                  context = "Tournament name input",
                },
              },
            },
          },
          {
            type = "column",
            spacing = 12,
            children = {
              {
                type = "label",
                text = { message = "Players", context = "Tournament players heading" },
                typography = "title_medium",
              },
              {
                type = "form_field",
                label = { message = "Player name", context = "Tournament player name label" },
                description = {
                  message = "Enter one player at a time.",
                  context = "Player name help",
                },
                binding = "tournament_player_name",
                rules = {
                  {
                    type = "nonblank",
                    message = {
                      message = "Enter a player name before adding.",
                      context = "Player name validation",
                    },
                  },
                  {
                    type = "max_bytes",
                    maximum = 128,
                    message = {
                      message = "Player names must be 128 UTF-8 bytes or shorter.",
                      context = "Player name validation",
                    },
                  },
                },
                children = {
                  {
                    type = "text_field",
                    value = "",
                    binding = "tournament_player_name",
                    placeholder = {
                      message = "Enter a player name",
                      context = "Player name hint",
                    },
                    accessible_name = {
                      message = "Player name",
                      context = "Player name input",
                    },
                  },
                },
              },
              {
                type = "column",
                spacing = 8,
                children = {
                  {
                    type = "button",
                    text = { message = "Add player", context = "Player add action" },
                    action = "tournament.player_add",
                    style = "tonal",
                  },
                  {
                    type = "button",
                    text = { message = "Clear list", context = "Player clear action" },
                    action = "tournament.player_clear",
                    style = "text",
                    visible_state_key = "tournament.has_players",
                  },
                },
              },
              {
                type = "label",
                text = "",
                binding = "tournament_players_status",
                state_key = "tournament.players_status",
              },
              {
                type = "repeat",
                collection = "tournament_players",
                spacing = 8,
                template = {
                  type = "row",
                  classes = "roster-item",
                  spacing = 8,
                  children = {
                    { type = "label", text = { item = "name" }, flex = 1 },
                    {
                      type = "button",
                      text = "−",
                      accessible_name = { item = "remove_action" },
                      action = "tournament.player_remove",
                      arguments = { player_id = { key = true } },
                      style = "text",
                    },
                  },
                },
              },
            },
          },
          {
            type = "number_stepper",
            text = { message = "Racks per match (best of)", context = "Tournament rack setting" },
            min = 1,
            max = 99,
            step = 2,
            value = 1,
            binding = "tournament_racks",
            state_key = "tournament.racks",
          },
          {
            type = "paragraph",
            text = {
              message = "Choose an odd best-of rack count so every match has a winner.",
              context = "Tournament format description",
            },
          },
          {
            type = "button",
            text = { message = "Save tournament settings", context = "Tournament save action" },
            action = "tournament.save_setup",
            style = "filled",
            enabled_state_key = "tournament.can_save",
          },
          {
            type = "label",
            text = "",
            binding = "tournament_status",
            state_key = "tournament.setup_status",
          },
        },
      },
    },
  },
}
