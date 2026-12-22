WITH player_logins AS (
    SELECT
        player_id,
        event_date,
        FIRST_VALUE(event_date) OVER (
            PARTITION BY player_id
            ORDER BY event_date
        ) AS first_date,
        LEAD(event_date) OVER (
            PARTITION BY player_id
            ORDER BY event_date
        ) AS next_date
    FROM Activity
)
SELECT
    ROUND(
        SUM(
            CASE
                WHEN event_date = first_date
                 AND DATEDIFF(next_date, first_date) = 1
                THEN 1
                ELSE 0
            END
        ) / COUNT(DISTINCT player_id),
        2
    ) AS fraction
FROM player_logins;
