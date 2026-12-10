---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-10 06:00:52 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 57 |
| CPU Cores (end) | 42 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 123 |
| Sample Rate | 2.05/sec |
| Health Score | 128% |
| Threads | 11 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 8 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (3 unique values: 42-59 cores)</summary>

```
1796900041 57
1796900046 57
1796900051 57
1796900056 57
1796900061 57
1796900066 57
1796900071 57
1796900076 57
1796900081 57
1796900086 57
1796900091 57
1796900096 59
1796900101 59
1796900106 59
1796900111 59
1796900116 59
1796900121 59
1796900126 59
1796900131 59
1796900136 59
```
</details>

---

