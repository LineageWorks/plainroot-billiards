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
            text = { message = "League standings", context = "League standings title" },
            typography = "headline_small",
          },
          {
            type = "paragraph",
            text = {
              message = "Wins earn 3 points, draws earn 1, and losses earn 0. Rankings use points, rack difference, racks won, and player name.",
              context = "League standings description",
            },
          },
          {
            type = "label",
            text = "",
            binding = "league_standings_status",
            state_key = "league.standings_status",
          },
          {
            type = "repeat",
            collection = "league_standings",
            spacing = 16,
            template = {
              type = "padding",
              padding = 12,
              classes = "standings-card",
              children = {
                {
                  type = "column",
                  spacing = 4,
                  children = {
                    {
                      type = "row",
                      spacing = 12,
                      children = {
                        {
                          type = "label",
                          text = { item = "rank" },
                          typography = "title_medium",
                        },
                        {
                          type = "label",
                          text = { item = "name" },
                          typography = "title_medium",
                          flex = 1,
                        },
                        {
                          type = "label",
                          text = { item = "points" },
                          typography = "title_medium",
                        },
                      },
                    },
                    {
                      type = "paragraph",
                      text = { item = "summary" },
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
