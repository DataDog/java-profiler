---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-01 04:59:08 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 53 |
| CPU Cores (end) | 51 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 109 |
| Sample Rate | 1.82/sec |
| Health Score | 114% |
| Threads | 7 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 9 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (4 unique values: 51-64 cores)</summary>

```
1796118858 53
1796118863 53
1796118868 53
1796118873 53
1796118878 53
1796118883 53
1796118888 53
1796118893 53
1796118898 53
1796118903 53
1796118908 62
1796118913 62
1796118918 62
1796118923 62
1796118928 62
1796118933 62
1796118938 62
1796118943 62
1796118948 64
1796118953 64
```
</details>

---

