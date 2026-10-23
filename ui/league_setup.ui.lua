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
            type = "label",
            text = { message = "League setup", context = "League setup title" },
            typography = "headline_small",
          },
          {
            type = "paragraph",
            text = {
              message = "Add players and choose the best-of rack count. Saving the league resets its schedule and results.",
              context = "League setup description",
            },
          },
          {
            type = "column",
            spacing = 12,
            children = {
              {
                type = "label",
                text = { message = "Players", context = "League players heading" },
                typography = "title_medium",
              },
              {
                type = "form_field",
                label = { message = "Player name", context = "Player name label" },
                description = {
                  message = "Enter one player at a time.",
                  context = "Player name help",
                },
                binding = "league_player_name",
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
                    binding = "league_player_name",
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
                    action = "league.player_add",
                    style = "filled_tonal",
                  },
                  {
                    type = "button",
                    text = { message = "Clear list", context = "Player clear action" },
                    action = "league.player_clear",
                    style = "text",
                  },
                },
              },
              {
                type = "label",
                text = "",
                binding = "league_players_status",
                state_key = "league.players_status",
              },
              {
                type = "repeat",
                collection = "league_players",
                spacing = 8,
                template = {
                  type = "row",
                  spacing = 8,
                  children = {
                    { type = "label", text = { item = "name" }, flex = 1 },
                    {
                      type = "button",
                      text = { message = "Remove player", context = "Player remove action" },
                      action = "league.player_remove",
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
            text = { message = "Racks per match (best of)", context = "League rack setting" },
            min = 1,
            max = 99,
            step = 1,
            value = 1,
            binding = "league_racks",
            state_key = "league.racks",
          },
          {
            type = "button",
            text = { message = "Save league setup", context = "League save action" },
            action = "league.save_setup",
            style = "filled",
          },
          {
            type = "label",
            text = "",
            binding = "league_status",
            state_key = "league.setup_status",
          },
        },
      },
    },
  },
}
