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
            text = { message = "Open one-on-one match", context = "Open match title" },
            typography = "headline_medium",
          },
          {
            type = "paragraph",
            text = {
              message = "Enter player names, then tap a player to add one rack. Play as long as you like.",
              context = "Open match instructions",
            },
          },
          {
            type = "column",
            spacing = 16,
            children = {
              {
                type = "column",
                spacing = 8,
                flex = 1,
                children = {
                  {
                    type = "label",
                    text = { message = "Player A name", context = "Open match player A label" },
                    typography = "title_small",
                  },
                  {
                    type = "text_field",
                    value = "",
                    binding = "open_player_a",
                    placeholder = { message = "Player A", context = "Open match player A hint" },
                    accessible_name = { message = "Player A name", context = "Open match player A input" },
                  },
                },
              },
              {
                type = "column",
                spacing = 8,
                flex = 1,
                children = {
                  {
                    type = "label",
                    text = { message = "Player B name", context = "Open match player B label" },
                    typography = "title_small",
                  },
                  {
                    type = "text_field",
                    value = "",
                    binding = "open_player_b",
                    placeholder = { message = "Player B", context = "Open match player B hint" },
                    accessible_name = { message = "Player B name", context = "Open match player B input" },
                  },
                },
              },
            },
          },
          {
            type = "padding",
            padding = 20,
            classes = "open-match-card",
            children = {
              {
                type = "column",
                spacing = 20,
                children = {
                  {
                    type = "row",
                    spacing = 12,
                    children = {
                      {
                        type = "label",
                        text = "0",
                        binding = "open_match_score_a",
                        state_key = "open_match.score_a",
                        typography = "display_small",
                        classes = "open-match-score",
                        flex = 1,
                      },
                      {
                        type = "label",
                        text = { message = "vs", context = "Match separator" },
                        typography = "title_large",
                        classes = "match-separator",
                      },
                      {
                        type = "label",
                        text = "0",
                        binding = "open_match_score_b",
                        state_key = "open_match.score_b",
                        typography = "display_small",
                        classes = "open-match-score",
                        flex = 1,
                      },
                    },
                  },
                  {
                    type = "row",
                    spacing = 12,
                    children = {
                      {
                        type = "button",
                        text = {
                          message = "Player A",
                          context = "Open match player A label",
                        },
                        binding = "open_player_a_button",
                        action = "open_match.add_rack_a",
                        accessible_name = { message = "Add a rack to player A", context = "Open match player A rack action" },
                        style = "filled",
                        classes = "open-match-player",
                        flex = 1,
                      },
                      {
                        type = "button",
                        text = {
                          message = "Player B",
                          context = "Open match player B label",
                        },
                        binding = "open_player_b_button",
                        action = "open_match.add_rack_b",
                        accessible_name = { message = "Add a rack to player B", context = "Open match player B rack action" },
                        style = "filled",
                        classes = "open-match-player",
                        flex = 1,
                      },
                    },
                  },
                },
              },
            },
          },
          {
            type = "label",
            text = "",
            binding = "open_match_status",
            state_key = "open_match.status",
          },
          {
            type = "button",
            text = { message = "New match", context = "Open match reset action" },
            action = "open_match.new",
            style = "text",
          },
        },
      },
    },
  },
}
