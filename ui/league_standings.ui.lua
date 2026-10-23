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
            type = "table",
            collection = "league_standings",
            accessible_name = {
              message = "Standings",
              context = "Standings table",
            },
            flex = 1,
            columns = {
              {
                field = "rank",
                header = { message = "Rank", context = "Standings column" },
                width_weight = 0.7,
              },
              {
                field = "name",
                header = { message = "Player", context = "Standings column" },
                width_weight = 3,
              },
              {
                field = "played",
                header = { message = "Played", context = "Standings column" },
                width_weight = 1,
              },
              {
                field = "wins",
                header = { message = "Wins", context = "Standings column" },
                width_weight = 0.8,
              },
              {
                field = "draws",
                header = { message = "Draws", context = "Standings column" },
                width_weight = 0.8,
              },
              {
                field = "losses",
                header = { message = "Losses", context = "Standings column" },
                width_weight = 0.8,
              },
              {
                field = "rack_difference",
                header = {
                  message = "Rack difference",
                  context = "Standings column",
                },
                width_weight = 1.5,
              },
              {
                field = "points",
                header = { message = "Points", context = "Standings column" },
                width_weight = 1,
              },
            },
          },
        },
      },
    },
  },
}
