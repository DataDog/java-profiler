---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 10:49:41 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 34 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1366 |
| Sample Rate | 22.77/sec |
| Health Score | 1423% |
| Threads | 14 |
| Allocations | 817 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1716 |
| Sample Rate | 28.60/sec |
| Health Score | 1788% |
| Threads | 18 |
| Allocations | 897 |

<details>
<summary>CPU Timeline (3 unique values: 30-60 cores)</summary>

```
1796831145 30
1796831150 30
1796831155 30
1796831160 30
1796831165 30
1796831170 30
1796831175 30
1796831180 30
1796831185 30
1796831190 30
1796831195 30
1796831200 60
1796831205 60
1796831210 30
1796831215 30
1796831220 30
1796831225 30
1796831230 30
1796831235 30
1796831240 30
```
</details>

---

