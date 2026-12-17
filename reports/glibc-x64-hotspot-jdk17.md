---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-17 07:43:11 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 65 |
| CPU Cores (end) | 96 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 123 |
| Sample Rate | 2.05/sec |
| Health Score | 128% |
| Threads | 14 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 9 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (6 unique values: 63-96 cores)</summary>

```
1797511171 65
1797511176 65
1797511181 65
1797511186 63
1797511191 63
1797511196 63
1797511201 66
1797511206 66
1797511211 75
1797511216 75
1797511221 77
1797511226 77
1797511231 77
1797511236 77
1797511241 77
1797511246 77
1797511251 96
1797511256 96
1797511261 96
1797511266 96
```
</details>

---

