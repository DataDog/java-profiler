---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-17 00:03:18 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 45 |
| CPU Cores (end) | 54 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 63 |
| Sample Rate | 1.05/sec |
| Health Score | 66% |
| Threads | 8 |
| Allocations | 78 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 9 |
| Sample Rate | 0.15/sec |
| Health Score | 9% |
| Threads | 6 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (3 unique values: 45-54 cores)</summary>

```
1797483583 45
1797483588 45
1797483593 45
1797483598 45
1797483603 45
1797483608 54
1797483613 54
1797483618 54
1797483623 54
1797483628 52
1797483633 52
1797483638 52
1797483643 52
1797483648 54
1797483653 54
1797483658 54
1797483663 54
1797483668 54
1797483673 54
1797483678 54
```
</details>

---

