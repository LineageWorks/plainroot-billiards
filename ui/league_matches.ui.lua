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
            type = "paragraph",
            text = {
              message = "Create a randomized round-robin schedule for the saved roster.",
              context = "League schedule description",
            },
          },
          {
            type = "button",
            text = { message = "Generate round-robin schedule", context = "League schedule action" },
            action = "league.generate_schedule",
            style = "filled",
          },
          {
            type = "label",
            text = "",
            binding = "league_matches_status",
            state_key = "league.matches_status",
          },
          {
            type = "row",
            spacing = 8,
            children = {
              {
                type = "button",
                text = { message = "Previous", context = "League round navigation" },
                action = "league.round_previous",
                style = "text",
                flex = 1,
              },
              {
                type = "number_stepper",
                text = { message = "Round", context = "League round selector" },
                min = 1,
                max = 255,
                step = 1,
                value = 1,
                binding = "league_round",
                state_key = "league.round",
                flex = 1,
              },
              {
                type = "button",
                text = { message = "Next", context = "League round navigation" },
                action = "league.round_next",
                style = "text",
                flex = 1,
              },
            },
          },
          {
            type = "column",
            spacing = 12,
            children = {
              {
                type = "repeat",
                collection = "league_active_matches",
                spacing = 16,
                template = {
                  type = "padding",
                  padding = 12,
                  classes = "match-card",
                  children = {
                    {
                      type = "column",
                      spacing = 8,
                      children = {
                        {
                          type = "row",
                          spacing = 8,
                          classes = "match-scoreline",
                          children = {
                            {
                              type = "label",
                              text = { item = "player_a" },
                              typography = "title_medium",
                              flex = 2,
                            },
                            {
                              type = "label",
                              text = { item = "score_a" },
                              typography = "title_large",
                              classes = "match-score",
                              flex = 1,
                            },
                            {
                              type = "label",
                              text = { item = "separator" },
                              typography = "title_medium",
                              classes = "match-separator",
                              flex = 1,
                            },
                            {
                              type = "label",
                              text = { item = "score_b" },
                              typography = "title_large",
                              classes = "match-score",
                              flex = 1,
                            },
                            {
                              type = "label",
                              text = { item = "player_b" },
                              typography = "title_medium",
                              flex = 2,
                            },
                          },
                        },
                        {
                          type = "column",
                          spacing = 4,
                          children = {
                            {
                              type = "button",
                              text = { message = "Add a rack to player A", context = "League rack action" },
                              action = "league.add_rack",
                              arguments = { match_id = { key = true }, player_a = true },
                              style = "tonal",
                            },
                            {
                              type = "button",
                              text = { message = "Add a rack to player B", context = "League rack action" },
                              action = "league.add_rack",
                              arguments = { match_id = { key = true }, player_a = false },
                              style = "tonal",
                            },
                          },
                        },
                      },
                    },
                  },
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
                text = { message = "Completed matches", context = "League completed matches heading" },
                typography = "title_large",
              },
              {
                type = "repeat",
                collection = "league_completed_matches",
                spacing = 12,
                template = {
                  type = "padding",
                  padding = 12,
                  classes = "match-card",
                  children = {
                    {
                      type = "row",
                      spacing = 8,
                      children = {
                        { type = "label", text = { item = "player_a" }, flex = 2 },
                        { type = "label", text = { item = "score_a" }, classes = "match-score", flex = 1 },
                        { type = "label", text = { item = "separator" }, classes = "match-separator", flex = 1 },
                        { type = "label", text = { item = "score_b" }, classes = "match-score", flex = 1 },
                        { type = "label", text = { item = "player_b" }, flex = 2 },
                      },
                    },
                  },
                },
              },
            },
          },
        },
      },
    },
  },
}
