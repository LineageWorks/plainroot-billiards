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
            text = "",
            binding = "tournament_saved_name",
            state_key = "tournament.name",
            typography = "title_large",
          },
          {
            type = "button",
            text = { message = "Generate bracket", context = "Tournament bracket action" },
            action = "tournament.generate_bracket",
            style = "filled",
          },
          {
            type = "label",
            text = "",
            binding = "tournament_bracket_status",
            state_key = "tournament.bracket_status",
          },
          {
            type = "row",
            spacing = 8,
            children = {
              {
                type = "button",
                text = { message = "Previous", context = "Tournament round navigation" },
                action = "tournament.round_previous",
                style = "text",
                flex = 1,
              },
              {
                type = "number_stepper",
                text = { message = "Round", context = "Tournament round selector" },
                min = 1,
                max = 8,
                step = 1,
                value = 1,
                binding = "tournament_round",
                state_key = "tournament.round",
                flex = 1,
              },
              {
                type = "button",
                text = { message = "Next", context = "Tournament round navigation" },
                action = "tournament.round_next",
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
                collection = "tournament_active_matches",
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
                              type = "row",
                              flex = 2,
                              children = {
                                {
                                  type = "button",
                                  text = { item = "player_a" },
                                  action = "tournament.add_rack",
                                  arguments = { match_id = { key = true }, player_a = true },
                                  style = "tonal",
                                  classes = "match-player match-player-a",
                                },
                                { type = "label", text = "", flex = 1 },
                              },
                            },
                            { type = "label", text = { item = "score_a" }, typography = "title_large", classes = "match-score", flex = 1 },
                            { type = "label", text = { item = "separator" }, typography = "title_medium", classes = "match-separator", flex = 1 },
                            { type = "label", text = { item = "score_b" }, typography = "title_large", classes = "match-score", flex = 1 },
                            {
                              type = "row",
                              flex = 2,
                              children = {
                                { type = "label", text = "", flex = 1 },
                                {
                                  type = "button",
                                  text = { item = "player_b" },
                                  action = "tournament.add_rack",
                                  arguments = { match_id = { key = true }, player_a = false },
                                  style = "tonal",
                                  classes = "match-player match-player-b",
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
          },
          {
            type = "column",
            spacing = 12,
            children = {
              {
                type = "label",
                text = { message = "Completed matches", context = "Tournament completed matches heading" },
                typography = "title_large",
              },
              {
                type = "repeat",
                collection = "tournament_completed_matches",
                spacing = 12,
                template = {
                  type = "padding",
                  padding = 12,
                  classes = "match-card",
                  children = {
                    {
                      type = "column",
                      spacing = 4,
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
                        {
                          type = "label",
                          text = { item = "result" },
                          typography = "body_medium",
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
                text = { message = "Waiting for previous round", context = "Tournament waiting matches heading" },
                typography = "title_large",
              },
              {
                type = "repeat",
                collection = "tournament_waiting_matches",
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
                        { type = "label", text = { item = "separator" }, classes = "match-separator", flex = 1 },
                        { type = "label", text = { item = "player_b" }, flex = 2 },
                      },
                    },
                  },
                },
              },
            },
          },
          {
            type = "label",
            text = { message = "Champion", context = "Tournament champion label" },
            typography = "title_medium",
          },
          {
            type = "label",
            text = "",
            binding = "tournament_champion",
            state_key = "tournament.champion",
            typography = "title_large",
          },
        },
      },
    },
  },
}
