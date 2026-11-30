---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-11-30 09:23:43 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 62 |
| CPU Cores (end) | 60 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 131 |
| Sample Rate | 2.18/sec |
| Health Score | 136% |
| Threads | 9 |
| Allocations | 42 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 10 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (2 unique values: 60-62 cores)</summary>

```
1796048120 62
1796048125 62
1796048131 60
1796048136 60
1796048141 60
1796048146 60
1796048151 60
1796048156 62
1796048161 62
1796048166 62
1796048171 62
1796048176 62
1796048181 62
1796048186 62
1796048191 62
1796048196 62
1796048201 62
1796048206 62
1796048211 62
1796048216 62
```
</details>

---

